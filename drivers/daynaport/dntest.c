/* DNTEST: drive DAYNAIOS.VXD from Win32 to prove its pass-through path (#50).
 * Lists the SCSI devices IOS knows, reads the DaynaPORT's MAC, then times
 * empty READs in the block mode the NDIS driver will use. Writes C:\DNTEST.TXT.
 *
 *   DNTEST [target lun] [-n reads] [-a async-reads]
 *   DNTEST time | time0     where SCSI command time goes, as the BlueSCSI saw it; time0 also starts afresh
 *   DNTEST t130w | t130w0   T130X polling time per site (build -Waits); t130w0 also clears it
 *   DNTEST msense VENDOR pp MODE SENSE(6) page pp (hex), current and changeable, to the device whose
 *                           vendor starts with VENDOR; read only
 *   DNTEST dock [ser baud] [sw text] [sr] [pw reg hex] [pr] [ptest] [pp text] [pf file] [snd] [wav file] [ini] [set|setr Key=Value]
 *
 * Without target/lun it takes the first device whose vendor is "Dayna".
 * No C runtime: Windows 95 has no MSVCRT.DLL. */

#include <windows.h>
#include <stdarg.h>

#define IOCTL_LIST  1
#define IOCTL_EXEC  2
#define IOCTL_SELF  3
#define HDR         32
#define READ_SIZE   4096
#define BLK_FLAG    0x20    /* READ CDB[5]: whole 128-byte blocks (bluescsi/firmware/0004) */

static HANDLE        out_file, out_con, dev;
static LARGE_INTEGER qpf;
static BYTE          ibuf[HDR + READ_SIZE], obuf[HDR + READ_SIZE];

void *memset( void *d, int c, unsigned n )
{
    BYTE *p = d;
    while( n-- ) *p++ = (BYTE)c;
    return( d );
}

static void say( const char *fmt, ... )
{
    char    line[512];
    DWORD   n;
    va_list ap;

    va_start( ap, fmt );
    n = (DWORD)wvsprintfA( line, fmt, ap );
    va_end( ap );
    WriteFile( out_con, line, n, &n, NULL );
    WriteFile( out_file, line, n, &n, NULL );
}

static DWORD us_since( LARGE_INTEGER *t0 )
{
    LARGE_INTEGER t;

    QueryPerformanceCounter( &t );
    return( (DWORD)((t.QuadPart - t0->QuadPart) * 1000000 / qpf.QuadPart) );
}

static int num( const char *p )
{
    int v = 0;
    while( *p >= '0' && *p <= '9' ) v = v * 10 + (*p++ - '0');
    return( v );
}

static int split( char *p, char **argv, int max )
{
    int argc = 0;

    while( *p && argc < max ) {
        while( *p == ' ' || *p == '\t' ) ++p;
        if( *p == 0 ) break;
        if( *p == '"' ) {
            argv[argc++] = ++p;
            while( *p && *p != '"' ) ++p;
        } else {
            argv[argc++] = p;
            while( *p && *p != ' ' && *p != '\t' ) ++p;
        }
        if( *p ) *p++ = 0;
    }
    return( argc );
}

/* One command through the VxD; returns bytes of data that came back. */
static int exec( DWORD dcb, const BYTE *cdb, int cdblen, int dir, DWORD len, DWORD *us )
{
    LARGE_INTEGER t0;
    DWORD         got = 0;
    int           i;

    memset( ibuf, 0, HDR );
    *(DWORD *)&ibuf[0] = dcb;
    ibuf[4] = (BYTE)cdblen;
    ibuf[5] = (BYTE)dir;
    *(DWORD *)&ibuf[8] = len;
    *(DWORD *)&ibuf[12] = 5;
    for( i = 0; i < cdblen; i++ ) ibuf[16 + i] = cdb[i];
    QueryPerformanceCounter( &t0 );
    if( !DeviceIoControl( dev, IOCTL_EXEC, ibuf, dir == 2 ? HDR + len : HDR, obuf, HDR + len, &got, NULL ) ) {
        say( "  DeviceIoControl failed, error %lu\r\n", GetLastError() );
        return( -1 );
    }
    if( us ) *us = us_since( &t0 );
    return( (int)got - HDR );
}

static int hexnum( const char *p )
{
    int v = 0;
    for( ;; p++ ) {
        if( *p >= '0' && *p <= '9' ) v = v * 16 + (*p - '0');
        else if( (*p | 0x20) >= 'a' && (*p | 0x20) <= 'f' ) v = v * 16 + ((*p | 0x20) - 'a' + 10);
        else return( v );
    }
}

static void status( const char *what, DWORD us )
{
    say( "%s: IOR %u SRB %02X SCSI %02X xfer %lu, %lu us, sense %02X/%02X/%02X\r\n", what,
         *(WORD *)&obuf[0], obuf[2], obuf[3], *(DWORD *)&obuf[4], us,
         obuf[8], obuf[8 + 2] & 0x0F, obuf[8 + 12] );
}

/* The dock's serial and parallel ports, through the DaynaPORT's vendor command 1Ch 40h-45h
 * (bluescsi firmware usb_dock.cpp). Each word is one action, in order. */
static void dock_status( DWORD dcb )
{
    BYTE  c[6] = { 0x1C, 0x40, 0, 0, 52, 0 };
    DWORD us;
    BYTE *b = &obuf[HDR];
    int   n = exec( dcb, c, 6, 1, 52, &us );

    if( n < 40 ) { say( "  status: %d bytes\r\n", n ); return; }
    say( "  serial %s: %lu baud, LCR %02X MCR %02X CTS flow %u, MSR %02X LSR %02X\r\n",
         (b[0] & 1) ? "up" : "absent", *(DWORD *)&b[8], b[4], b[3], b[5], b[1], b[2] );
    say( "    waiting: %u to read, %u to send; received %lu, sent %lu, overruns %lu\r\n",
         *(WORD *)&b[12], *(WORD *)&b[14], *(DWORD *)&b[24], *(DWORD *)&b[28], *(DWORD *)&b[32] );
    say( "  parallel %s: registers %02X %02X %02X %02X %02X %02X %02X\r\n",
         (b[0] & 2) ? "up" : "absent", b[16], b[17], b[18], b[19], b[20], b[21], b[22] );
    say( "  USB control: %u queued, in flight %02X (FF none), %lu failed\r\n", b[6], b[7], *(DWORD *)&b[36] );
    if( n >= 52 )
        say( "  print: %u waiting, %u free, state %02X, %lu printed\r\n",
             *(WORD *)&b[40], *(WORD *)&b[42], b[44], *(DWORD *)&b[46] );
}

static int dock_out( DWORD dcb, BYTE sub, const BYTE *data, int len );

/* Print data waiting on the BlueSCSI, space free, state; -1 if the status cannot be read */
static int print_state( DWORD dcb, WORD *waiting, WORD *space, BYTE *state )
{
    BYTE  c[6] = { 0x1C, 0x40, 0, 0, 52, 0 };
    DWORD us;

    if( exec( dcb, c, 6, 1, 52, &us ) < 52 || obuf[3] != 0 ) return( -1 );
    *waiting = *(WORD *)&obuf[HDR + 40];
    *space = *(WORD *)&obuf[HDR + 42];
    *state = obuf[HDR + 44];
    return( 0 );
}

/* A file to the printer through the BlueSCSI's print queue (1C 46): each block only once the
 * queue has room for it, then wait for the queue to empty. */
static void print_file( DWORD dcb, const char *path )
{
    HANDLE f = CreateFileA( path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL );
    BYTE   blk[512];
    DWORD  got = 0, sent = 0, t0 = GetTickCount(), idle;
    WORD   waiting, space;
    BYTE   state;

    if( f == INVALID_HANDLE_VALUE ) { say( "print: cannot open %s\r\n", path ); return; }
    while( ReadFile( f, blk, sizeof( blk ), &got, NULL ) && got ) {
        for( idle = GetTickCount();; ) {
            if( print_state( dcb, &waiting, &space, &state ) ) { say( "print: status failed\r\n" ); goto done; }
            if( space >= got ) break;
            if( GetTickCount() - idle > 30000 ) { say( "print: no room for 30 s, state %02X\r\n", state ); goto done; }
            Sleep( 50 );
        }
        if( dock_out( dcb, 0x46, blk, (int)got ) ) { say( "print: block refused at %lu\r\n", sent ); goto done; }
        sent += got;
    }
    for( idle = GetTickCount();; ) {
        if( print_state( dcb, &waiting, &space, &state ) ) { say( "print: status failed\r\n" ); break; }
        if( waiting == 0 && state == 0 ) break;
        if( GetTickCount() - idle > 60000 ) { say( "print: %u still waiting after 60 s, state %02X\r\n", waiting, state ); break; }
        Sleep( 100 );
    }
done:
    CloseHandle( f );
    say( "print: %lu bytes sent in %lu ms\r\n", sent, GetTickCount() - t0 );
}

static int dock_out( DWORD dcb, BYTE sub, const BYTE *data, int len )
{
    BYTE  c[6] = { 0x1C, 0, 0, 0, 0, 0 };
    DWORD us;
    int   i;

    c[1] = sub; c[3] = (BYTE)(len >> 8); c[4] = (BYTE)len;
    for( i = 0; i < len; i++ ) ibuf[HDR + i] = data[i];
    if( exec( dcb, c, 6, 2, (DWORD)len, &us ) < 0 ) return( -1 );
    if( obuf[3] != 0 ) { say( "  1C %02X: SCSI status %02X\r\n", sub, obuf[3] ); return( -1 ); }
    return( 0 );
}

/* Sound buffer on the BlueSCSI (status bytes 52-63): free bytes, flags, frames played, short packets */
static int sound_state( DWORD dcb, WORD *space, BYTE *flags, DWORD *played, DWORD *under )
{
    BYTE  c[6] = { 0x1C, 0x40, 0, 0, 64, 0 };
    DWORD us;

    if( exec( dcb, c, 6, 1, 64, &us ) < 64 || obuf[3] != 0 ) return( -1 );
    *space = *(WORD *)&obuf[HDR + 52];
    *flags = obuf[HDR + 54];
    *played = *(DWORD *)&obuf[HDR + 56];
    *under = *(DWORD *)&obuf[HDR + 60];
    return( 0 );
}

/* Plays a PCM WAV file through the dock's sound chip (1C 48 format, 1C 47 data). A block the
 * BlueSCSI refuses (buffer full) is sent again after a pause; nothing is skipped. */
static void play_wav( DWORD dcb, const char *path )
{
    HANDLE f = CreateFileA( path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL );
    BYTE   h[512], blk[512], fmt[4], flags;
    DWORD  got = 0, at = 12, len, data = 0, left = 0, sent = 0, retries = 0, t0, played, under, rate = 0;
    WORD   space, bits = 0, ch = 0, tag = 0;

    if( f == INVALID_HANDLE_VALUE ) { say( "wav: cannot open %s\r\n", path ); return; }
    if( !ReadFile( f, h, sizeof( h ), &got, NULL ) || got < 44 || *(DWORD *)&h[0] != 0x46464952 /* RIFF */
        || *(DWORD *)&h[8] != 0x45564157 /* WAVE */ ) { say( "wav: not a WAV file\r\n" ); goto done; }
    while( at + 8 <= got ) {      /* chunks: "fmt " then "data", within the first 512 bytes */
        len = *(DWORD *)&h[at + 4];
        if( *(DWORD *)&h[at] == 0x20746D66 && at + 24 <= got ) {
            tag = *(WORD *)&h[at + 8]; ch = *(WORD *)&h[at + 10]; rate = *(DWORD *)&h[at + 12]; bits = *(WORD *)&h[at + 22];
        }
        else if( *(DWORD *)&h[at] == 0x61746164 ) { data = at + 8; left = len; break; }
        at += 8 + len + (len & 1);
    }
    if( tag != 1 || !data || (bits != 8 && bits != 16) || (ch != 1 && ch != 2) || rate < 4000 || rate > 48000 ) {
        say( "wav: needs PCM 8/16-bit, mono/stereo, 4000-48000 Hz (tag %u, %u-bit, %u ch, %lu Hz)\r\n", tag, bits, ch, rate );
        goto done;
    }
    say( "wav: %lu Hz, %u-bit, %u channel(s), %lu bytes\r\n", rate, bits, ch, left );
    fmt[0] = (BYTE)rate; fmt[1] = (BYTE)(rate >> 8); fmt[2] = (BYTE)bits; fmt[3] = (BYTE)ch;
    if( dock_out( dcb, 0x48, fmt, 4 ) ) { say( "wav: format refused (DockSound = 1 in bluescsi.ini? dock attached?)\r\n" ); goto done; }
    SetFilePointer( f, (LONG)data, NULL, FILE_BEGIN );
    t0 = GetTickCount();
    while( left && ReadFile( f, blk, left < sizeof( blk ) ? left : sizeof( blk ), &got, NULL ) && got ) {
        BYTE c[6] = { 0x1C, 0x47, 0, 0, 0, 0 };
        DWORD us;
        int k;
        c[3] = (BYTE)(got >> 8); c[4] = (BYTE)got;
        for( ;; ) {
            for( k = 0; k < (int)got; k++ ) ibuf[HDR + k] = blk[k];
            if( exec( dcb, c, 6, 2, got, &us ) < 0 ) goto done;
            if( obuf[3] == 0 ) break;
            if( ++retries > 100000 ) { say( "wav: refused too often\r\n" ); goto done; }
            Sleep( 20 );
        }
        sent += got; left -= got;
    }
    say( "wav: %lu bytes sent in %lu ms, %lu resends while full\r\n", sent, GetTickCount() - t0, retries );
    for( t0 = GetTickCount(); GetTickCount() - t0 < 5000; Sleep( 100 ) )      /* let the buffer play out */
        if( !sound_state( dcb, &space, &flags, &played, &under ) && space >= 16383 ) break;
done:
    CloseHandle( f );
    if( !sound_state( dcb, &space, &flags, &played, &under ) )
        say( "sound: flags %02X, %u bytes free, %lu frames played, %lu short packets\r\n", flags, space, played, under );
}

static int dock_regs( DWORD dcb, BYTE *r )
{
    BYTE  c[6] = { 0x1C, 0x45, 0, 0, 7, 0 };
    DWORD us;
    int   i;

    if( exec( dcb, c, 6, 1, 7, &us ) < 7 || obuf[3] != 0 ) { say( "  parallel read failed\r\n" ); return( -1 ); }
    for( i = 0; i < 7; i++ ) r[i] = obuf[HDR + i];
    return( 0 );
}

static void dock_run( DWORD dcb, int argc, char **argv )
{
    BYTE  d[256], r[7];
    DWORD us;
    int   i, k, n;

    for( i = 0; i < argc; i++ ) {
        if( !lstrcmpiA( argv[i], "ser" ) && i + 1 < argc ) {
            DWORD baud = (DWORD)num( argv[++i] );
            d[0] = (BYTE)baud; d[1] = (BYTE)(baud >> 8); d[2] = (BYTE)(baud >> 16); d[3] = (BYTE)(baud >> 24);
            d[4] = 0x03; d[5] = 0x03; d[6] = 0; d[7] = 0;      /* 8N1, DTR and RTS on, no flow control */
            say( "serial set %lu 8N1: %s\r\n", baud, dock_out( dcb, 0x41, d, 8 ) ? "failed" : "ok" );
        }
        else if( !lstrcmpiA( argv[i], "sw" ) && i + 1 < argc ) {
            for( n = 0; argv[i + 1][n] && n < 200; n++ ) d[n] = (BYTE)argv[i + 1][n];
            d[n++] = '\r'; d[n++] = '\n';
            i++;
            say( "serial write %d bytes: %s\r\n", n, dock_out( dcb, 0x42, d, n ) ? "failed" : "ok" );
        }
        else if( !lstrcmpiA( argv[i], "sr" ) ) {
            BYTE c[6] = { 0x1C, 0x43, 0, 2, 0, 0 };
            n = exec( dcb, c, 6, 1, 512, &us );
            k = n >= 2 ? *(WORD *)&obuf[HDR] : -1;
            say( "serial read: %d bytes", k );
            if( k > 0 ) {
                say( ": " );
                for( n = 0; n < k && n < 200; n++ ) {
                    BYTE ch = obuf[HDR + 2 + n];
                    if( ch >= ' ' && ch < 127 ) say( "%c", ch ); else say( "<%02X>", ch );
                }
            }
            say( "\r\n" );
        }
        else if( !lstrcmpiA( argv[i], "pw" ) && i + 2 < argc ) {
            d[0] = (BYTE)num( argv[i + 1] ); d[1] = (BYTE)hexnum( argv[i + 2] );
            i += 2;
            say( "parallel register %u = %02X: %s\r\n", d[0], d[1], dock_out( dcb, 0x44, d, 2 ) ? "failed" : "ok" );
        }
        else if( !lstrcmpiA( argv[i], "pr" ) ) {
            if( !dock_regs( dcb, r ) )
                say( "parallel registers %02X %02X %02X %02X %02X %02X %02X\r\n", r[0], r[1], r[2], r[3], r[4], r[5], r[6] );
        }
        else if( !lstrcmpiA( argv[i], "ptest" ) ) {
            /* PS/2 mode, output enabled: the data latch reads back what was written, no device needed */
            static const BYTE pat[4] = { 0x55, 0xAA, 0x00, 0xFF };
            int bad = 0;
            for( k = 0; k < 4; k++ ) {
                d[0] = 0; d[1] = pat[k];
                if( dock_out( dcb, 0x44, d, 2 ) || dock_regs( dcb, r ) ) { bad = -1; break; }
                say( "  data %02X -> read %02X\r\n", pat[k], r[4] );
                if( r[4] != pat[k] ) bad++;
            }
            say( "parallel latch test: %s\r\n", bad < 0 ? "failed to run" : bad ? "MISMATCH" : "pass" );
        }
        else if( !lstrcmpiA( argv[i], "ini" ) ) {
            /* bluescsi.ini with secret values shown as [set]: the Toolbox does not serve it */
            BYTE c[6] = { 0x1C, 0x50, 0, 4000 >> 8, 4000 & 0xFF, 0 };
            n = exec( dcb, c, 6, 1, 4000, &us );
            if( n <= 0 || obuf[3] != 0 ) say( "settings: not read (firmware before 0066?)\r\n" );
            else for( k = 0; k < n && obuf[HDR + k]; k++ ) say( "%c", obuf[HDR + k] );
        }
        else if( (!lstrcmpiA( argv[i], "set" ) || !lstrcmpiA( argv[i], "setr" )) && i + 1 < argc ) {
            /* one Key=Value from the firmware's list; setr restarts the BlueSCSI to apply it */
            BYTE c[6] = { 0x1C, 0x51, 0, 0, 0, 0 };
            DWORD got;
            c[2] = (BYTE)(argv[i][3] ? 1 : 0);
            for( n = 0; argv[i + 1][n] && n < 63; n++ ) ibuf[HDR + n] = (BYTE)argv[i + 1][n];
            c[4] = (BYTE)n;
            got = (DWORD)exec( dcb, c, 6, 2, (DWORD)n, &us );
            say( "setting %s: %s\r\n", argv[i + 1], (int)got < 0 || obuf[3] != 0 ? "refused" : c[2] ? "saved, BlueSCSI restarting" : "saved, applies at the next start" );
            i++;
        }
        else if( !lstrcmpiA( argv[i], "pf" ) && i + 1 < argc ) {
            print_file( dcb, argv[++i] );
        }
        else if( !lstrcmpiA( argv[i], "wav" ) && i + 1 < argc ) {
            play_wav( dcb, argv[++i] );
        }
        else if( !lstrcmpiA( argv[i], "snd" ) ) {
            WORD space; BYTE flags; DWORD played, under;
            if( sound_state( dcb, &space, &flags, &played, &under ) ) say( "sound: status needs firmware wav1 or later\r\n" );
            else say( "sound: flags %02X (1 device up, 2 taking data), %u bytes free, %lu frames played, %lu short packets\r\n",
                      flags, space, played, under );
        }
        else if( !lstrcmpiA( argv[i], "pp" ) && i + 1 < argc ) {
            /* Centronics by hand, one register write per step: data, strobe low, strobe high,
             * then wait for BUSY to clear (status bit 7 reads 1 when the printer is not busy) */
            const char *t = argv[++i];
            int sent = 0, w;
            BYTE line[204];
            for( n = 0; t[n] && n < 200; n++ ) line[n] = (t[n] == '_') ? ' ' : (BYTE)t[n];
            line[n++] = '\r'; line[n++] = '\n';
            if( dock_regs( dcb, r ) ) break;
            say( "printer status %02X before\r\n", r[0] );
            for( k = 0; k < n; k++ ) {
                for( w = 0; w < 400; w++ ) {      /* up to about 10 s: a dot-matrix line */
                    if( dock_regs( dcb, r ) ) break;
                    if( r[0] & 0x80 ) break;
                    Sleep( 20 );
                }
                if( !(r[0] & 0x80) ) { say( "  printer busy at byte %d, status %02X\r\n", k, r[0] ); break; }
                d[0] = 0; d[1] = line[k];
                if( dock_out( dcb, 0x44, d, 2 ) ) break;
                d[0] = 2; d[1] = 0x0D;
                if( dock_out( dcb, 0x44, d, 2 ) ) break;
                d[1] = 0x0C;
                if( dock_out( dcb, 0x44, d, 2 ) ) break;
                sent++;
            }
            say( "printed %d of %d bytes\r\n", sent, n );
        }
        else say( "unknown dock action: %s\r\n", argv[i] );
    }
    dock_status( dcb );
}

static void run( int argc, char **argv )
{
    static BYTE list[HDR * 32];
    BYTE  c_mac[6]  = { 0x09, 0, 0, 0, 18, 0 };
    BYTE  c_read[6] = { 0x08, 0, 0, READ_SIZE >> 8, READ_SIZE & 0xFF, 0xC0 | BLK_FLAG };
    DWORD got = 0, dcb = 0, us, total = 0, worst = 0;
    int   i, n, reads = 20, async = 50, want_t = -1, want_l = -1, t130x = 0, bell = 0, stime = 0, rxon = 0, dock = 0;
    const char *ms_vendor = NULL;
    int   ms_page = 0;
    LARGE_INTEGER t0;

    for( i = 1; i < argc; i++ ) {
        if( i == 1 && lstrcmpiA( argv[i], "dock" ) == 0 ) { dock = 2; break; }
        if( i == 1 && lstrcmpiA( argv[i], "msense" ) == 0 && argc == 4 ) { ms_vendor = argv[2]; ms_page = hexnum( argv[3] ) & 0x3F; break; }
        if( lstrcmpiA( argv[i], "t130x" ) == 0 ) t130x = 1;
        else if( lstrcmpiA( argv[i], "t130w" ) == 0 ) t130x = 2;
        else if( lstrcmpiA( argv[i], "t130w0" ) == 0 ) t130x = 3;
        else if( lstrcmpiA( argv[i], "bell" ) == 0 ) bell = 1;
        else if( lstrcmpiA( argv[i], "time" ) == 0 ) stime = 1;
        else if( lstrcmpiA( argv[i], "time0" ) == 0 ) stime = 2;
        else if( lstrcmpiA( argv[i], "rxon" ) == 0 ) rxon = 1;
        else if( lstrcmpiA( argv[i], "-n" ) == 0 && i + 1 < argc ) reads = num( argv[++i] );
        else if( lstrcmpiA( argv[i], "-a" ) == 0 && i + 1 < argc ) async = num( argv[++i] );
        else if( (argv[i][0] < '0' || argv[i][0] > '9') && !(i == 1 && !lstrcmpiA( argv[i], "net" )) ) {
            /* a word read as a number would be ID 0, the boot disk on this machine */
            say( "unknown argument: %s\r\n", argv[i] );
            return;
        }
        else if( want_t < 0 ) want_t = num( argv[i] );
        else want_l = num( argv[i] );
    }

    if( argc > 1 && lstrcmpiA( argv[1], "net" ) == 0 ) {
        HANDLE nd = CreateFileA( "\\\\.\\DAYNANET", 0, 0, NULL, OPEN_EXISTING, 0, NULL );
        if( nd == INVALID_HANDLE_VALUE ) {
            say( "cannot open \\\\.\\DAYNANET, error %lu\r\n", GetLastError() );
            return;
        }
        if( !DeviceIoControl( nd, 1, NULL, 0, obuf, 64, &got, NULL ) )
            say( "DAYNANET status failed, error %lu\r\n", GetLastError() );
        else
            say( "DAYNANET stage %lu, NDIS status %08lX, SRB %02X, block %u, MAC %02X:%02X:%02X:%02X:%02X:%02X\r\n",
                 *(DWORD *)&obuf[0], *(DWORD *)&obuf[4], obuf[8], obuf[9],
                 obuf[10], obuf[11], obuf[12], obuf[13], obuf[14], obuf[15] );
        if( got >= 24 )
            say( "DAYNANET loaded at %lu ms, now %lu ms\r\n", *(DWORD *)&obuf[16], *(DWORD *)&obuf[20] );
        if( got >= 64 ) {
            DWORD *w = (DWORD *)&obuf[24];
            say( "READs %lu: parked %lu, quick %lu, handed back for a send %lu\r\n", w[0], w[1], w[2], w[3] );
            say( "sent %lu (errors %lu), received %lu (errors %lu)\r\n", w[4], w[6], w[5], w[7] );
            say( "READ busy %u, send busy %u, poll %u, last send SRB %02X, delay %lu ms\r\n",
                 obuf[56], obuf[57], obuf[58], obuf[59], *(DWORD *)&obuf[60] );
        }
        CloseHandle( nd );
        return;
    }

    dev = CreateFileA( "\\\\.\\DAYNAIOS", 0, 0, NULL, OPEN_EXISTING, 0, NULL );
    if( dev == INVALID_HANDLE_VALUE ) {
        say( "cannot open \\\\.\\DAYNAIOS, error %lu (is DAYNAIOS.VXD in IOSUBSYS?)\r\n",
             GetLastError() );
        return;
    }
    if( !DeviceIoControl( dev, IOCTL_LIST, NULL, 0, list, sizeof list, &got, NULL ) ) {
        say( "list failed, error %lu\r\n", GetLastError() );
        return;
    }
    say( "%lu devices from IOS:\r\n", got / HDR );
    for( i = 0; i < (int)(got / HDR); i++ ) {
        BYTE *e = &list[i * HDR];
        char  name[25];
        int   k;

        for( k = 0; k < 24; k++ ) name[k] = (e[8 + k] >= ' ' && e[8 + k] < 127) ? e[8 + k] : '.';
        name[24] = 0;
        say( "  DCB %08lX bus %u ID %u LUN %u type %02X  %s\r\n",
             *(DWORD *)e, e[4], e[5], e[6], e[7], name );
        if( dcb ) continue;
        if( ms_vendor ) {
            for( k = 0; ms_vendor[k] && ms_vendor[k] == e[8 + k]; k++ ) ;
            if( !ms_vendor[k] ) dcb = *(DWORD *)e;
            continue;
        }
        if( want_t >= 0 ? (e[5] == want_t && e[6] == (want_l < 0 ? 0 : want_l))
                        : (e[8] == 'D' && e[9] == 'a' && e[10] == 'y' && e[11] == 'n' && e[12] == 'a') )
            dcb = *(DWORD *)e;
    }
    if( !dcb ) {
        say( "no DaynaPORT found\r\n" );
        return;
    }
    say( "using DCB %08lX\r\n", dcb );

    if( ms_vendor ) {
        /* DBD clear: older drives refuse it (the NEC/Fujitsu MO, sense 05/24). The page starts after
         * the 4-byte header and the block descriptor it announces. */
        BYTE c_ms[6] = { 0x1A, 0, 0, 0, 255, 0 };
        int pc, k;

        for( pc = 0; pc < 2; pc++ ) {
            BYTE *b = &obuf[HDR];

            c_ms[2] = (BYTE)((pc << 6) | ms_page);
            memset( obuf, 0, HDR + 255 );
            n = exec( dcb, c_ms, 6, 1, 255, &us );
            if( n < 0 ) return;
            status( pc ? "changeable" : "current", us );
            n = *(DWORD *)&obuf[4];
            for( k = 0; k < n && k < 64; k++ ) say( "%s%02X", k % 16 ? " " : "\r\n  ", b[k] );
            say( "\r\n" );
            if( ms_page == 2 && n >= 4 + 2 + 12 ) {
                BYTE *q = b + 4 + b[3];
                say( "  page %02X len %u: buffer full %u/256, empty %u/256, bus inactivity %u, disconnect time %u, connect time %u, max burst %u x512, flags %02X\r\n",
                     q[0], q[1], q[2], q[3], (q[4] << 8) | q[5], (q[6] << 8) | q[7], (q[8] << 8) | q[9],
                     (q[10] << 8) | q[11], q[12] );
            }
        }
        return;
    }

    if( dock ) {
        dock_run( dcb, argc - dock, argv + dock );
        return;
    }

    if( t130x >= 2 ) {
        static const char *site[11] = { "bus free", "selection", "after command", "after data",
            "other phase", "PIO bytes", "first block", "later blocks", "end of command", "write flush",
            "reselection" };
        BYTE c_w[6] = { 0xC7, 'T', 0, 0, 0, 0 };
        DWORD *w = (DWORD *)&obuf[HDR], *s, ms;
        int c;

        c_w[2] = (BYTE)(t130x == 3 ? 2 : 1);
        n = exec( dcb, c_w, 6, 1, 4 + 2 * 11 * 16 + 20, &us );
        if( n < 0 ) return;
        status( "T130X waits", us );
        if( w[0] != 0x57583154 ) {
            say( "  not a T130X -Waits build\r\n" );
            return;
        }
        /* Estimate: a read 2.75 us on the 5160's bus, a stall 10 us plus its read. */
        for( c = 0; c < 2; c++ ) {
            say( "  %s:\r\n    site             calls     ms total   us each   us longest\r\n",
                 c ? "DaynaPORT" : "disks and other devices" );
            for( i = 0; i < 11; i++ ) {
                s = &w[1 + (c * 11 + i) * 4];
                if( !s[0] ) continue;
                ms = (s[1] * 11 + s[2] * 51) / 4000;
                say( "    %-15s %7lu %10lu %9lu %11lu\r\n", site[i], s[0], ms,
                     (s[1] * 11 + s[2] * 51) / 4 / s[0], s[3] );
            }
        }
        if( *(DWORD *)&obuf[4] >= 4 + 2 * 11 * 16 + 20 ) {
            s = &w[1 + 2 * 11 * 4];
            /* -Probe build: armed, already asking, latched, no latch, reads to latch.
             * -Hold build: held, REQ within the poll, resumed inline, by IRQ, by timer. */
            say( "  probe/hold counters: %lu %lu %lu %lu %lu\r\n", s[0], s[1], s[2], s[3], s[4] );
        }
        if( t130x == 3 ) say( "  cleared\r\n" );
        return;
    }

    if( t130x ) {
        BYTE c_stats[6] = { 0xC7, 'T', 0, 0, 136, 0 };
        DWORD *w = (DWORD *)&obuf[HDR];

        n = exec( dcb, c_stats, 6, 1, 136, &us );
        if( n < 0 ) return;
        status( "T130X counters", us );
        if( w[11] != 0x58303154 ) {
            say( "  not T130X\r\n" );
            return;
        }
        say( "  IRQ %lu: handler %lu, ours %lu, reselections %lu, doorbells %lu\r\n", w[0], w[1], w[2], w[8], w[3] );
        say( "  READs parked %lu, timer %lu, timed out %lu, gave way to a send %lu, parked now %lu, sends forwarded %lu\r\n",
             w[4], w[5], w[6], w[7], w[9], w[12] );
        say( "  BAS %02X bus %02X 53C400 %02X armed %u\r\n", obuf[HDR + 40], obuf[HDR + 41],
             obuf[HDR + 42], obuf[HDR + 43] );
        say( "  rings found latched by the timer %lu; last stray call: BAS %02X bus %02X 53C400 %02X armed %u\r\n",
             w[13], obuf[HDR + 56], obuf[HDR + 57], obuf[HDR + 58], obuf[HDR + 59] );
        if( *(DWORD *)&obuf[4] >= 92 ) {
            char ev[33];
            for( i = 0; i < 32; i++ ) ev[i] = obuf[HDR + 60 + i] ? obuf[HDR + 60 + i] : '.';
            ev[32] = 0;
            say( "  events, oldest first: %s\r\n", ev );
        }
        if( *(DWORD *)&obuf[4] >= 100 )
            say( "  at the last timeout: data %02X ICR %02X mode %02X TCR %02X; timeouts with the bus held %lu\r\n",
                 obuf[HDR + 92], obuf[HDR + 93], obuf[HDR + 94], obuf[HDR + 95], w[24] );
        if( *(DWORD *)&obuf[4] >= 116 )
            say( "  DaynaPORT bytes: out %lu block + %lu PIO, in %lu block + %lu PIO\r\n", w[25], w[26], w[27], w[28] );
        if( *(DWORD *)&obuf[4] >= 128 )
            say( "  commands %lu, blocks %lu, status reads waiting for a block %lu\r\n", w[29], w[30], w[31] );
        if( *(DWORD *)&obuf[4] >= 132 ) {
            static const char *const wide[4] = { "not tested yet", "16-bit, the card does not take 32", "testing", "32-bit" };
            say( "  data moves: %s (disk reads used to find out: %lu)\r\n", wide[w[32] & 3], w[32] >> 8 );
        }
        if( *(DWORD *)&obuf[4] >= 136 )
            say( "  disk reads sent again because bytes were lost: %lu\r\n", w[33] );
        return;
    }

    if( rxon ) {
        /* After the target restarts its receiver stays off until DAYNANET next opens it. */
        BYTE c_rx[6] = { 0x0E, 0, 0, 0, 0, 0x80 };

        exec( dcb, c_rx, 6, 0, 0, &us );
        status( "receiver on", us );
        return;
    }
    if( bell ) {
        BYTE c_bell[6] = { 0x1C, 0x7F, 0, 0, 56, 0 };
        DWORD *w = (DWORD *)&obuf[HDR];

        n = exec( dcb, c_bell, 6, 1, 56, &us );
        if( n < 0 ) return;
        status( "doorbell counters", us );
        if( n < 54 ) return;
        say( "  armed %lu, rang %lu, refused %lu, skipped (SCSI busy) %lu\r\n", w[0], w[1], w[2], w[3] );
        say( "  longest wait %lu ms, waits over 1 s %lu; armed now %u, queued %u\r\n", w[4], w[5],
             obuf[HDR + 52], obuf[HDR + 53] );
        say( "  frames sent %lu, refused by the radio %lu; inbound dropped (ring full) %lu\r\n",
             w[6], w[7], w[8] );
        if( w[9] )
            say( "  answers %lu: frame in to reply out %lu ms mean, %lu longest; in to READ %lu ms mean\r\n",
                 w[9], w[10] / w[9], w[11], w[12] / w[9] );
        if( n >= 55 ) say( "  features %02X (01: WRITE takes its padding)\r\n", obuf[HDR + 54] );
        else say( "  features: none reported (54-byte reply)\r\n" );
        return;
    }

    if( stime ) {
        /* Layout: scsi_timing.cpp in the BlueSCSI firmware */
        BYTE c_time[6] = { 0x1C, 0x7E, 0, 1, 0x30, 0 };
        DWORD *w = (DWORD *)&obuf[HDR];

        if( stime == 2 ) c_time[2] = 1;
        n = exec( dcb, c_time, 6, 1, 304, &us );
        if( n < 0 ) return;
        status( "command timing", us );
        if( n < 304 || obuf[3] != 0 ) { say( "  this firmware does not count command time\r\n" ); return; }
        say( "  over %lu ms\r\n", w[0] );
        say( "  answered in 50 us %lu, 200 us %lu, 1 ms %lu, 5 ms %lu, 20 ms %lu, longer %lu\r\n",
             w[1], w[2], w[3], w[4], w[5], w[6] );
        say( "  longest pass, us: USB %lu, network %lu, print %lu, log %lu, SD check %lu\r\n",
             w[7], w[8], w[9], w[10], w[11] );
        for( i = 0; i < 8; i++ ) {
            DWORD *s = &w[12 + i * 8];
            BYTE  *op = (BYTE *)&s[7];
            if( !s[0] ) continue;
            say( "  slot %d: %lu commands; mean/longest us: to answer %lu/%lu (%02X), to act %lu/%lu (%02X), whole %lu/%lu (%02X)\r\n",
                 i, s[0], s[1] / s[0], s[2], op[0], s[3] / s[0], s[4], op[1], s[5] / s[0], s[6], op[2] );
        }
        return;
    }

    n = exec( dcb, c_mac, 6, 1, 18, &us );
    if( n < 0 ) return;
    status( "MAC read", us );
    say( "  MAC %02X:%02X:%02X:%02X:%02X:%02X\r\n",
         obuf[HDR], obuf[HDR + 1], obuf[HDR + 2], obuf[HDR + 3], obuf[HDR + 4], obuf[HDR + 5] );

    for( i = 0; i < reads; i++ ) {
        n = exec( dcb, c_read, 6, 1, READ_SIZE, &us );
        if( n < 0 ) return;
        if( i == 0 ) {
            status( "first READ", us );
            say( "  header %02X %02X %02X %02X %02X %02X\r\n", obuf[HDR], obuf[HDR + 1],
                 obuf[HDR + 2], obuf[HDR + 3], obuf[HDR + 4], obuf[HDR + 5] );
        }
        total += us;
        if( us > worst ) worst = us;
    }
    if( reads ) say( "%d READs, mean %lu us, worst %lu us\r\n", reads, total / reads, worst );

    /* The same READ through the ring-0 API, each submitted from the last one's
       callback inside DAYNAIOS: no DeviceIoControl round trip or copy per READ. */
    if( async ) {
        memset( ibuf, 0, HDR );
        *(DWORD *)&ibuf[0] = dcb;
        ibuf[4] = 6;
        ibuf[5] = 1;
        *(WORD *)&ibuf[6] = (WORD)async;
        *(DWORD *)&ibuf[8] = READ_SIZE;
        *(DWORD *)&ibuf[12] = 5;
        for( i = 0; i < 6; i++ ) ibuf[16 + i] = c_read[i];
        QueryPerformanceCounter( &t0 );
        if( !DeviceIoControl( dev, IOCTL_SELF, ibuf, HDR, obuf, 16, &got, NULL ) ) {
            say( "async self-test failed, error %lu\r\n", GetLastError() );
            return;
        }
        us = us_since( &t0 );
        say( "async: %lu of %d READs, %lu errors, %lu bytes, last IOR %u SRB %02X SCSI %02X, %lu us each\r\n",
             *(DWORD *)&obuf[0], async, *(DWORD *)&obuf[4], *(DWORD *)&obuf[8], *(WORD *)&obuf[12],
             obuf[14], obuf[15], us / async );
    }
}

void entry( void )
{
    char *argv[16];
    int   argc;

    out_con = GetStdHandle( STD_OUTPUT_HANDLE );
    out_file = CreateFileA( "C:\\DNTEST.TXT", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                            FILE_ATTRIBUTE_NORMAL, NULL );
    QueryPerformanceFrequency( &qpf );
    argc = split( GetCommandLineA(), argv, 16 );
    run( argc, argv );
    if( dev && dev != INVALID_HANDLE_VALUE ) CloseHandle( dev );
    CloseHandle( out_file );
    ExitProcess( 0 );
}
