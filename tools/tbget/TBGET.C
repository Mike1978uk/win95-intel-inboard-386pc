/* TBGET: the BlueSCSI Toolbox through Windows 95's 32-bit ASPI layer, for files on the
 * BlueSCSI's SD card (log.txt, bluescsi.ini) without taking the board out (#50). The DOS
 * client SCSITB finds no device from an MS-DOS Prompt on the 5160.
 *
 *   TBGET ha t                    list the shared folder (D0h)
 *   TBGET ha t index file         copy entry `index` to `file` (D1h, 4 KB a block)
 *   TBGET ha t -put file name     send `file` to the shared folder as `name` (D3h-D5h,
 *                                 512 bytes a block, block index absolute as SCSITB sends it)
 *   TBGET ha t -reboot            restart the BlueSCSI (DBh "BOOT", our firmware 0003): the
 *                                 bootloader flashes a BlueSCSI_*.bin put on the SD root
 *   TBGET ha t -del name          delete `name` from the shared folder (DCh "DEL", our
 *                                 firmware); refused while it is a mounted image
 *   TBGET ha t -delf name         the same, closing a mounted image first: reboot after
 *   TBGET ha t -time              the BlueSCSI's internet time (DDh "TIME", our firmware)
 *   TBGET ha t -settime           the same, then set the Windows clock from it, for a PC
 *                                 with no battery clock. Both wait up to two minutes for
 *                                 the BlueSCSI to fetch the time
 *
 * The listing goes to the console and C:\TBGET.TXT.
 * Build with Open Watcom (static C library, no MSVCRT.DLL on Windows 95):
 *   wcl386 -bt=nt -l=nt -os -s -fe=TBGET.EXE TBGET.C */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#pragma pack(1)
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
#pragma pack()

typedef DWORD (__cdecl *ASPI_INFO)( void );
typedef DWORD (__cdecl *ASPI_SEND)( void * );

static ASPI_SEND    send_srb;
static FILE         *out;

static void say( const char *fmt, ... )
{
    va_list ap;

    va_start( ap, fmt );
    vprintf( fmt, ap );
    va_end( ap );
    va_start( ap, fmt );
    vfprintf( out, fmt, ap );
    va_end( ap );
    fflush( out );
}

static void wait_srb( volatile BYTE *status )
{
    DWORD t0 = GetTickCount();

    while( *status == 0 && GetTickCount() - t0 < 5000 ) {
        Sleep( 0 );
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

static BYTE buf[4096];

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
    HINSTANCE   dll;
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

    out = fopen( "C:\\TBGET.TXT", "w" );
    if( out == NULL || argc < 3 ) {
        return( 1 );
    }
    dll = LoadLibrary( "WNASPI32.DLL" );
    send_srb = dll ? (ASPI_SEND)GetProcAddress( dll, "SendASPI32Command" ) : NULL;
    if( send_srb == NULL ) {
        say( "WNASPI32.DLL or SendASPI32Command missing\n" );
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
        fclose( out );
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
        fclose( out );
        return( !i );
    }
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
            fclose( out );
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
        fclose( out );
        return( !i );
    }
    if( argc >= 6 && strcmp( argv[3], "-put" ) == 0 ) {
        i = put( ha, t, argv[4], argv[5] );
        fclose( out );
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
        fclose( out );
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
        if( !cmd10( ha, t, cdb, buf, sizeof( buf ), &s ) ) {
            say( "GET_FILE block %lu failed: st %02X ha %02X tg %02X\n", blk, s.Status, s.HaStat,
                 s.TargStat );
            break;
        }
        n = size - got < sizeof( buf ) ? size - got : sizeof( buf );
        fwrite( buf, 1, n, f );
        got += n;
    }
    fclose( f );
    say( "%s: %lu of %lu bytes\n", argv[4], got, size );
    fclose( out );
    return( 0 );
}
