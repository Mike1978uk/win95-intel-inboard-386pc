/* TBGET: the BlueSCSI Toolbox through ASPI, for files on the BlueSCSI's SD card (log.txt) and its
 * firmware, without taking the board out (#50). One source, two programs: TBGET.EXE for Windows 95
 * (WNASPI32.DLL) and TBGETD.EXE for DOS on any PC (a DOS ASPI manager in CONFIG.SYS), which also
 * reaches a BlueSCSI whose Windows drivers are not there or do not start.
 *
 *   TBGET ha t                    list the shared folder (D0h)
 *   TBGET ha t index file         copy entry `index` to `file` (D1h, 4 KB a block)
 *   TBGET ha t -put file name     send `file` to the shared folder as `name` (D3h-D5h,
 *                                 512 bytes a block, block index absolute as SCSITB sends it)
 *   TBGET ha t -flash file        send firmware `file` and have the BlueSCSI check it whole and for
 *                                 this board (DBh "INST", our firmware 0088); only a good one is
 *                                 kept, and flashed by the next -reboot
 *   TBGET ha t -reboot            restart the BlueSCSI (DBh "BOOT", our firmware 0003): the
 *                                 bootloader flashes a BlueSCSI_*.bin put on the SD root
 *   TBGET ha t -del name          delete `name` from the shared folder (DCh "DEL", our
 *                                 firmware); refused while it is a mounted image
 *   TBGET ha t -delf name         the same, closing a mounted image first: reboot after
 *   TBGET ha t -time              the BlueSCSI's internet time (DDh "TIME", our firmware)
 *   TBGET ha t -settime           the same, then set the Windows clock from it, for a PC
 *                                 with no battery clock. Both wait up to two minutes for
 *                                 the BlueSCSI to fetch the time (Windows only)
 *
 * The listing goes to the console and, under Windows, C:\TBGET.TXT.
 * Build: build.ps1 (Open Watcom, static C library: Windows 95 has no MSVCRT.DLL). */
#ifdef __DOS__
#include <dos.h>
#include <fcntl.h>
typedef unsigned char   BYTE;
typedef unsigned short  WORD;
typedef unsigned long   DWORD;
#else
#include <windows.h>
#endif
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#pragma pack(1)
#ifdef __DOS__
typedef struct {
    BYTE  Cmd, Status, HaId, Flags;
    DWORD HdrRsvd;
    BYTE  Target, Lun;
    DWORD BufLen;
    BYTE  SenseLen;
    BYTE  __far *BufPointer;
    void  __far *Link;
    BYTE  CDBLen, HaStat, TargStat;
    void  __far *PostProc;
    BYTE  Rsvd2[34];
    BYTE  CDB[16];
    BYTE  Sense[18];
} SRB_EXEC;
#else
typedef struct {
    BYTE  Cmd, Status, HaId, Flags;
    DWORD HdrRsvd;
    BYTE  HA_Count, HA_SCSI_ID;
    BYTE  HA_ManagerId[16], HA_Identifier[16], HA_Unique[16];
    WORD  Rsvd;
} SRB_HAINQ;
typedef struct {
    BYTE  Cmd, Status, HaId, Flags;
    DWORD HdrRsvd;
    BYTE  Target, Lun;
    WORD  Rsvd1;
    DWORD BufLen;
    BYTE  *BufPointer;
    BYTE  SenseLen, CDBLen, HaStat, TargStat;
    void  *PostProc;
    BYTE  Rsvd2[20];
    BYTE  CDB[16];
    BYTE  Sense[18];
} SRB_EXEC;
#endif
#pragma pack()

#ifdef __DOS__
typedef void (__far __cdecl *ASPI_SEND)( void __far * );
#define TICKS()     (*(volatile DWORD __far *)MK_FP( 0x40, 0x6C ) * 55)
#define IDLE()
#define IDLE_SLOW()
#else
typedef DWORD (__cdecl *ASPI_SEND)( void * );
#define TICKS()     GetTickCount()
#define IDLE()      Sleep( 0 )
#define IDLE_SLOW() Sleep( 50 )
#endif

static ASPI_SEND    send_srb;
static FILE         *out;

static void say( const char *fmt, ... )
{
    va_list ap;

    va_start( ap, fmt );
    vprintf( fmt, ap );
    va_end( ap );
    if( out == NULL ) {
        return;
    }
    va_start( ap, fmt );
    vfprintf( out, fmt, ap );
    va_end( ap );
    fflush( out );
}

static void finish( void )
{
    if( out != NULL ) {
        fclose( out );
    }
}

static ASPI_SEND find_aspi( void )
{
#ifdef __DOS__
    ASPI_SEND   entry = NULL;
    int         h, ok;

    if( _dos_open( "SCSIMGR$", O_RDONLY, &h ) != 0 ) {
        return( NULL );
    }
    ok = 0;
    _asm {
        push  ds
        mov   ax, 4402h
        mov   bx, h
        mov   cx, 4
        push  ss
        pop   ds
        lea   dx, entry
        int   21h
        pop   ds
        jc    failed
        mov   ok, 1
    failed:
    }
    _dos_close( h );
    return( ok ? entry : NULL );
#else
    HINSTANCE   dll = LoadLibrary( "WNASPI32.DLL" );

    return( dll ? (ASPI_SEND)GetProcAddress( dll, "SendASPI32Command" ) : NULL );
#endif
}

static DWORD    wait_ms = 5000;     /* until the user is told */

/* No time limit: Windows' ASPI layer (APIX.VXD) keeps a pointer inside the SRB until the command
 * completes, and a blue screen follows if the SRB is reused or the program has ended by then. */
static void wait_srb( volatile BYTE *status )
{
    DWORD t0 = TICKS();
    int   slow = 0;

    while( *status == 0 ) {
        if( slow ) {
            IDLE_SLOW();
        } else if( TICKS() - t0 < wait_ms ) {
            IDLE();
        } else {
            slow = 1;
            say( "no answer after %lu s, still waiting (do not end this program)\n", wait_ms / 1000 );
        }
    }
    if( slow ) {
        say( "answered after %lu ms\n", TICKS() - t0 );
    }
}

static BYTE dir_flag = 0x08;

static int cmd10( int ha, int t, BYTE *cdb, BYTE *buf, DWORD len, SRB_EXEC *s )
{
    memset( s, 0, sizeof( *s ) );
    s->Cmd = 2;
    s->HaId = (BYTE)ha;
    s->Flags = dir_flag;
    s->Target = (BYTE)t;
    s->BufLen = len;
    s->BufPointer = buf;
    s->SenseLen = 14;
    s->CDBLen = 10;
    memcpy( s->CDB, cdb, 10 );
    send_srb( s );
    wait_srb( &s->Status );
    return( s->Status == 1 );
}

#define GET_BLOCK   4096    /* what D1h sends */
#define FLASH_BLOCK 8192    /* a multiple of 512; the larger, the fewer commands for the PC */

static BYTE buf[FLASH_BLOCK];

/* A nibble at a time: a DOS PC may have a 4.77 MHz 8088, and 1 MB to get through */
static DWORD crc32( DWORD crc, const BYTE *p, unsigned n )
{
    static DWORD    tab[16];
    unsigned        i, k;

    if( tab[1] == 0 ) {
        for( i = 0; i < 16; i++ ) {
            tab[i] = i;
            for( k = 0; k < 4; k++ ) {
                tab[i] = tab[i] & 1 ? tab[i] >> 1 ^ 0xEDB88320 : tab[i] >> 1;
            }
        }
    }
    while( n-- ) {
        crc ^= *p++;
        crc = crc >> 4 ^ tab[(BYTE)crc & 15];
        crc = crc >> 4 ^ tab[(BYTE)crc & 15];
    }
    return( crc );
}

/* The BlueSCSI gives the file the name its bootloader flashes only once it has checked it, so a
 * transfer that breaks off leaves nothing that could be flashed. */
static int flash( int ha, int t, const char *file )
{
    SRB_EXEC    s;
    BYTE        cdb[10];
    FILE        *f = fopen( file, "rb" );
    DWORD       at = 0, crc = 0xFFFFFFFF;
    unsigned    n;
    int         i, ok;

    if( f == NULL ) {
        say( "cannot open %s\n", file );
        return( 1 );
    }
    dir_flag = 0x10;
    memset( cdb, 0, 10 );
    cdb[0] = 0xD3;
    memset( buf, 0, 33 );
    strcpy( (char *)buf, "update.tmp" );
    ok = cmd10( ha, t, cdb, buf, 33, &s );
    while( ok && (n = fread( buf, 1, FLASH_BLOCK, f )) > 0 ) {
        crc = crc32( crc, buf, n );
        memset( cdb, 0, 10 );
        cdb[0] = 0xD4;
        cdb[1] = (BYTE)(n >> 8);
        cdb[2] = (BYTE)n;
        cdb[3] = (BYTE)(at >> 25);
        cdb[4] = (BYTE)(at >> 17);
        cdb[5] = (BYTE)(at >> 9);
        ok = cmd10( ha, t, cdb, buf, n, &s );
        at += n;
    }
    ok = ok && !ferror( f );
    fclose( f );
    if( !ok ) {
        say( "sending stopped at %lu bytes: st %02X ha %02X tg %02X\n", at, s.Status, s.HaStat, s.TargStat );
    }
    memset( cdb, 0, 10 );
    cdb[0] = 0xD5;
    dir_flag = 0x18;
    cmd10( ha, t, cdb, buf, 0, &s );
    if( !ok ) {
        return( 1 );
    }
    crc = ~crc;
    memset( cdb, 0, 10 );
    cdb[0] = 0xDB;
    memcpy( cdb + 1, "INST", 4 );
    for( i = 0; i < 4; i++ ) {
        buf[i] = (BYTE)(crc >> (24 - 8 * i));
    }
    dir_flag = 0x10;
    wait_ms = 30000;        /* it reads the whole file back from its SD card */
    ok = cmd10( ha, t, cdb, buf, 4, &s );
    if( ok ) {
        say( "%lu bytes sent and checked: flashed at the next restart (-reboot)\n", at );
    } else {
        say( "refused (damaged on the way, not for this board, or firmware before 0088): "
             "st %02X ha %02X tg %02X\n", s.Status, s.HaStat, s.TargStat );
    }
    return( !ok );
}

static int put( int ha, int t, const char *file, const char *name )
{
    SRB_EXEC    s;
    BYTE        cdb[10];
    FILE        *f = fopen( file, "rb" );
    DWORD       blk;
    size_t      n;

    if( f == NULL ) {
        say( "cannot open %s\n", file );
        return( 1 );
    }
    dir_flag = 0x10;
    memset( cdb, 0, 10 );
    cdb[0] = 0xD3;
    memset( buf, 0, 33 );
    strncpy( (char *)buf, name, 32 );
    if( !cmd10( ha, t, cdb, buf, 33, &s ) ) {
        say( "SEND_FILE_PREP failed: st %02X ha %02X tg %02X\n", s.Status, s.HaStat, s.TargStat );
        return( 1 );
    }
    for( blk = 0; (n = fread( buf, 1, 512, f )) > 0; ++blk ) {
        memset( cdb, 0, 10 );
        cdb[0] = 0xD4;
        cdb[1] = (BYTE)(n >> 8);
        cdb[2] = (BYTE)n;
        cdb[3] = (BYTE)(blk >> 16);
        cdb[4] = (BYTE)(blk >> 8);
        cdb[5] = (BYTE)blk;
        if( !cmd10( ha, t, cdb, buf, (DWORD)n, &s ) ) {
            say( "SEND_FILE_10 block %lu failed: st %02X ha %02X tg %02X\n", blk, s.Status,
                 s.HaStat, s.TargStat );
            break;
        }
    }
    fclose( f );
    memset( cdb, 0, 10 );
    cdb[0] = 0xD5;
    memset( buf, 0, 4 );
    cmd10( ha, t, cdb, buf, 4, &s );
    say( "sent %s as %s: %lu block(s), end st %02X\n", file, name, blk, s.Status );
    dir_flag = 0x08;
    return( 0 );
}

int main( int argc, char **argv )
{
    SRB_EXEC    s;
    BYTE        cdb[10];
    FILE        *f;
    DWORD       size;
    DWORD       got;
    DWORD       blk;
    DWORD       n;
    int         ha;
    int         t;
    int         i;
    int         cnt;

#ifndef __DOS__
    out = fopen( "C:\\TBGET.TXT", "w" );
    if( out == NULL ) {
        return( 1 );
    }
#endif
    if( argc < 3 ) {
        say( "TBGET ha t [index file | -put file name | -flash file | -reboot | -del name | -delf name"
             " | -time | -settime]\n" );
        return( 1 );
    }
    send_srb = find_aspi();
    if( send_srb == NULL ) {
        say( "no ASPI manager found\n" );
        return( 1 );
    }
    ha = atoi( argv[1] );
    t = atoi( argv[2] );
    if( argc >= 4 && strcmp( argv[3], "-reboot" ) == 0 ) {
        memset( cdb, 0, 10 );
        cdb[0] = 0xDB;
        memcpy( cdb + 1, "BOOT", 4 );
        dir_flag = 0x18;    /* no data phase */
        i = cmd10( ha, t, cdb, buf, 0, &s );
        say( "reboot %s: st %02X ha %02X tg %02X\n", i ?"accepted" : "refused", s.Status, s.HaStat, s.TargStat );
        finish();
        return( !i );
    }
    if( argc >= 5 && (strcmp( argv[3], "-del" ) == 0 || strcmp( argv[3], "-delf" ) == 0) ) {
        memset( cdb, 0, 10 );
        cdb[0] = 0xDC;
        memcpy( cdb + 1, "DEL", 3 );
        cdb[4] = argv[3][4] == 'f';
        memset( buf, 0, 33 );
        strncpy( (char *)buf, argv[4], 32 );
        dir_flag = 0x10;
        i = cmd10( ha, t, cdb, buf, 33, &s );
        say( "delete %s %s: st %02X ha %02X tg %02X\n", argv[4], i ? "done" : "refused", s.Status, s.HaStat, s.TargStat );
        finish();
        return( !i );
    }
    if( argc >= 5 && strcmp( argv[3], "-flash" ) == 0 ) {
        i = flash( ha, t, argv[4] );
        finish();
        return( i );
    }
#ifndef __DOS__
    if( argc >= 4 && (strcmp( argv[3], "-time" ) == 0 || strcmp( argv[3], "-settime" ) == 0) ) {
        ULONGLONG   secs = 0, ft;
        DWORD       age;
        FILETIME    f;
        SYSTEMTIME  st;
        /* Run at startup, the BlueSCSI may not have the time yet: keep asking for two minutes */
        for( cnt = 0; ; cnt++ ) {
            memset( cdb, 0, 10 );
            cdb[0] = 0xDD;
            memcpy( cdb + 1, "TIME", 4 );
            memset( buf, 0, 16 );
            i = cmd10( ha, t, cdb, buf, 16, &s );
            if( !i || (buf[8] & 1) || cnt >= 24 )
                break;
            Sleep( 5000 );
        }
        if( !i || !(buf[8] & 1) ) {
            say( "time %s: st %02X ha %02X tg %02X\n", i ? "not known yet" : "refused", s.Status, s.HaStat, s.TargStat );
            finish();
            return( 1 );
        }
        for( n = 0; n < 8; n++ ) secs = secs << 8 | buf[n];
        age = (DWORD)buf[12] << 24 | (DWORD)buf[13] << 16 | (DWORD)buf[14] << 8 | buf[15];
        ft = secs * 10000000 + 116444736000000000ULL;    /* FILETIME counts 100 ns from 1601 */
        f.dwLowDateTime = (DWORD)ft;
        f.dwHighDateTime = (DWORD)(ft >> 32);
        FileTimeToSystemTime( &f, &st );
        say( "BlueSCSI time %04u-%02u-%02u %02u:%02u:%02u UTC, fetched %lu s ago\n", st.wYear, st.wMonth,
             st.wDay, st.wHour, st.wMinute, st.wSecond, age );
        if( argv[3][1] == 's' ) {
            i = SetSystemTime( &st );
            say( "Windows clock %s\n", i ? "set" : "not set" );
        }
        finish();
        return( !i );
    }
#endif
    if( argc >= 6 && strcmp( argv[3], "-put" ) == 0 ) {
        i = put( ha, t, argv[4], argv[5] );
        finish();
        return( i );
    }
    memset( cdb, 0, 10 );
    cdb[0] = 0xD2;
    if( !cmd10( ha, t, cdb, buf, 1, &s ) ) {
        say( "COUNT_FILES failed: st %02X ha %02X tg %02X\n", s.Status, s.HaStat, s.TargStat );
        return( 1 );
    }
    cnt = buf[0];
    if( argc < 5 ) {
        memset( cdb, 0, 10 );
        cdb[0] = 0xD0;
        memset( buf, 0, sizeof( buf ) );
        if( !cmd10( ha, t, cdb, buf, (DWORD)cnt * 40, &s ) ) {
            say( "LIST_FILES failed: st %02X ha %02X tg %02X\n", s.Status, s.HaStat, s.TargStat );
            return( 1 );
        }
        say( "%d entries\n", cnt );
        for( i = 0; i < cnt; ++i ) {
            BYTE *e = buf + i * 40;

            size = ((DWORD)e[36] << 24) | ((DWORD)e[37] << 16) | ((DWORD)e[38] << 8) | e[39];
            say( "%3d %s %10lu%s %.33s\n", e[0], e[1] ? "file" : "dir ", size,
                 e[35] ? "+4G" : "", (char *)e + 2 );
        }
        finish();
        return( 0 );
    }
    /* Size from the listing, so the last block is cut to the file's length. */
    i = atoi( argv[3] );
    memset( cdb, 0, 10 );
    cdb[0] = 0xD0;
    if( !cmd10( ha, t, cdb, buf, (DWORD)cnt * 40, &s ) || i >= cnt ) {
        say( "no entry %d\n", i );
        return( 1 );
    }
    size = ((DWORD)buf[i * 40 + 36] << 24) | ((DWORD)buf[i * 40 + 37] << 16) |
           ((DWORD)buf[i * 40 + 38] << 8) | buf[i * 40 + 39];
    f = fopen( argv[4], "wb" );
    if( f == NULL ) {
        return( 1 );
    }
    for( got = 0, blk = 0; got < size; ++blk ) {
        memset( cdb, 0, 10 );
        cdb[0] = 0xD1;
        cdb[1] = (BYTE)i;
        cdb[2] = (BYTE)(blk >> 24);
        cdb[3] = (BYTE)(blk >> 16);
        cdb[4] = (BYTE)(blk >> 8);
        cdb[5] = (BYTE)blk;
        if( !cmd10( ha, t, cdb, buf, GET_BLOCK, &s ) ) {
            say( "GET_FILE block %lu failed: st %02X ha %02X tg %02X\n", blk, s.Status, s.HaStat,
                 s.TargStat );
            break;
        }
        n = size - got < GET_BLOCK ? size - got : GET_BLOCK;
        fwrite( buf, 1, (size_t)n, f );
        got += n;
    }
    fclose( f );
    say( "%s: %lu of %lu bytes\n", argv[4], got, size );
    finish();
    return( got != size );
}
