/* WAVPLAY: play a WAV file on a named wave-out device through the Windows sound API, and report
 * each step's result. Tests DOCKSND.DRV the way any program uses it.
 *
 *   WAVPLAY file.wav [device-name-prefix [volume-percent [P]]]     default prefix "BlueSCSI"
 *   P pauses for 2 s after the fourth buffer and reports how far the sound went on meanwhile.
 *
 * Lists the wave-out devices, opens the first whose name starts with the prefix in the file's
 * own format, writes the data in 8 KB buffers and waits for each. Writes C:\WINDOWS\TEMP\WAVPLAY.TXT.
 * MAPPER as the name plays on the device Windows prefers, as most programs do.
 * REMAP does the same after telling the Sound Mapper to read its preferred device again.
 * No C runtime: Windows 95 has no MSVCRT.DLL. */

#include <windows.h>
#include <mmsystem.h>
#include <stdarg.h>

#define BUFS  4
#define BUFSZ 8192

static HANDLE out_con, out_file;
static BYTE   data[BUFS][BUFSZ];
static WAVEHDR hdr[BUFS];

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

static int split( char *p, char **argv, int max )
{
    int argc = 0;
    while( *p && argc < max ) {
        while( *p == ' ' ) p++;
        if( !*p ) break;
        if( *p == '"' ) { argv[argc++] = ++p; while( *p && *p != '"' ) p++; }
        else { argv[argc++] = p; while( *p && *p != ' ' ) p++; }
        if( *p ) *p++ = 0;
    }
    return( argc );
}

static int prefix( const char *s, const char *p )
{
    while( *p ) if( *s++ != *p++ ) return( 0 );
    return( 1 );
}

static void run( int argc, char **argv )
{
    const char  *want = argc > 2 ? argv[2] : "BlueSCSI";
    HANDLE       f;
    BYTE         h[512];
    DWORD        got = 0, at = 12, len, data_at = 0, left = 0, t0;
    WAVEFORMATEX fmt;
    HWAVEOUT     wo;
    WAVEOUTCAPSA caps;
    MMTIME       pos;
    UINT         n, i, dev = (UINT)-1, k;
    DWORD        vol;
    MMRESULT     r;
    int          paused = 0;

    if( argc < 2 ) { say( "usage: WAVPLAY file.wav [device-name-prefix [volume-percent]]\r\n" ); return; }
    n = waveOutGetNumDevs();
    say( "%u wave-out device(s):\r\n", n );
    for( i = 0; i < n; i++ ) {
        if( waveOutGetDevCapsA( i, &caps, sizeof( caps ) ) ) continue;
        say( "  %u: %s, formats %08lX\r\n", i, caps.szPname, caps.dwFormats );
        if( dev == (UINT)-1 && prefix( caps.szPname, want ) ) dev = i;
    }
    if( prefix( "MAPPER", want ) || prefix( "REMAP", want ) ) dev = WAVE_MAPPER;
    else if( dev == (UINT)-1 ) { say( "no device named %s...\r\n", want ); return; }

    f = CreateFileA( argv[1], GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL );
    if( f == INVALID_HANDLE_VALUE ) { say( "cannot open %s\r\n", argv[1] ); return; }
    if( !ReadFile( f, h, sizeof( h ), &got, NULL ) || got < 44 || *(DWORD *)&h[0] != 0x46464952
        || *(DWORD *)&h[8] != 0x45564157 ) { say( "not a WAV file\r\n" ); goto done; }
    fmt.wFormatTag = 0;
    while( at + 8 <= got ) {
        len = *(DWORD *)&h[at + 4];
        if( *(DWORD *)&h[at] == 0x20746D66 && at + 24 <= got ) {
            fmt.wFormatTag = *(WORD *)&h[at + 8]; fmt.nChannels = *(WORD *)&h[at + 10];
            fmt.nSamplesPerSec = *(DWORD *)&h[at + 12]; fmt.nAvgBytesPerSec = *(DWORD *)&h[at + 16];
            fmt.nBlockAlign = *(WORD *)&h[at + 20]; fmt.wBitsPerSample = *(WORD *)&h[at + 22];
            fmt.cbSize = 0;
        }
        else if( *(DWORD *)&h[at] == 0x61746164 ) { data_at = at + 8; left = len; break; }
        at += 8 + len + (len & 1);
    }
    if( !data_at || fmt.wFormatTag != WAVE_FORMAT_PCM ) { say( "needs a PCM WAV file\r\n" ); goto done; }
    say( "file: %lu Hz, %u-bit, %u channel(s), %lu bytes\r\n", fmt.nSamplesPerSec, fmt.wBitsPerSample,
         fmt.nChannels, left );

    if( !lstrcmpiA( want, "REMAP" ) && waveOutOpen( &wo, WAVE_MAPPER, &fmt, 0, 0, CALLBACK_NULL ) == 0 ) {
        waveOutMessage( wo, 0x2001, 0, 8 );     /* DRVM_MAPPER_RECONFIGURE (MMDDK.H) */
        waveOutClose( wo );
    }
    r = waveOutOpen( &wo, dev, &fmt, 0, 0, CALLBACK_NULL );
    say( "open device %u in the file's format: %u%s\r\n", dev, r, r == WAVERR_BADFORMAT ? " (format refused)" : "" );
    if( r ) goto done;
    if( argc > 3 ) {
        const char *q = argv[3];
        for( vol = 0; *q >= '0' && *q <= '9'; q++ ) vol = vol * 10 + (DWORD)(*q - '0');
        vol = vol >= 100 ? 0xFFFF : vol * 0xFFFF / 100;
        r = waveOutSetVolume( wo, vol | (vol << 16) );
        say( "set volume %s%% (%04lX): %u\r\n", argv[3], vol, r );
        vol = 0;
        r = waveOutGetVolume( wo, &vol );
        say( "read back volume: %u, %08lX\r\n", r, vol );
    }
    SetFilePointer( f, (LONG)data_at, NULL, FILE_BEGIN );
    t0 = GetTickCount();
    for( k = 0; left; k = (k + 1) % BUFS ) {
        WAVEHDR *w = &hdr[k];
        if( w->dwFlags & WHDR_PREPARED ) {
            while( !(w->dwFlags & WHDR_DONE) ) Sleep( 20 );
            waveOutUnprepareHeader( wo, w, sizeof( *w ) );
        }
        if( !ReadFile( f, data[k], left < BUFSZ ? left : BUFSZ, &got, NULL ) || !got ) break;
        left -= got;
        w->lpData = (LPSTR)data[k]; w->dwBufferLength = got; w->dwFlags = 0; w->dwLoops = 0;
        if( (r = waveOutPrepareHeader( wo, w, sizeof( *w ) )) != 0 ) { say( "prepare: %u\r\n", r ); break; }
        if( (r = waveOutWrite( wo, w, sizeof( *w ) )) != 0 ) { say( "write: %u\r\n", r ); break; }
        if( argc > 4 && k == BUFS - 1 && !paused ) {
            DWORD p0, p1;
            paused = 1;
            Sleep( 1000 );
            pos.wType = TIME_BYTES;
            waveOutPause( wo );
            Sleep( 500 );
            waveOutGetPosition( wo, &pos, sizeof( pos ) ); p0 = pos.u.cb;
            Sleep( 1500 );
            waveOutGetPosition( wo, &pos, sizeof( pos ) ); p1 = pos.u.cb;
            waveOutRestart( wo );
            say( "paused at %lu, 1.5 s later %lu\r\n", p0, p1 );
        }
    }
    for( k = 0; k < BUFS; k++ )
        if( hdr[k].dwFlags & WHDR_PREPARED ) {
            for( i = 0; i < 500 && !(hdr[k].dwFlags & WHDR_DONE); i++ ) Sleep( 20 );
            waveOutUnprepareHeader( wo, &hdr[k], sizeof( hdr[k] ) );
        }
    pos.wType = TIME_BYTES;
    waveOutGetPosition( wo, &pos, sizeof( pos ) );
    say( "all buffers returned after %lu ms; position %lu bytes\r\n", GetTickCount() - t0, pos.u.cb );
    r = waveOutClose( wo );
    say( "close: %u\r\n", r );
done:
    CloseHandle( f );
}

void __cdecl entry( void )
{
    char *argv[8];
    int   argc;
    out_con = GetStdHandle( STD_OUTPUT_HANDLE );
    out_file = CreateFileA( "C:\\WINDOWS\\TEMP\\WAVPLAY.TXT", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL );
    argc = split( GetCommandLineA(), argv, 8 );
    run( argc, argv );
    CloseHandle( out_file );
    ExitProcess( 0 );
}
