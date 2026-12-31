/* LUNSCAN: INQUIRY to every LUN of chosen targets through Windows 95's ASPI layer, raw
 * replies logged, so a multi-LUN device that Windows handles can be set beside one it
 * does not (#50: BlueSCSI hosted LUNs against the Nakamichi changer).
 *
 *   LUNSCAN                  list the ASPI adapters
 *   LUNSCAN ha t [t ...]     INQUIRY LUN 0-7 of each target t on adapter ha
 *
 * Output to the console and C:\LUNSCAN.TXT. INQUIRY only: no medium or state is touched. */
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
    /* No time limit: APIX.VXD keeps a pointer in the SRB until it completes (tools/aspihold). */
    while( *status == 0 ) {
        Sleep( 0 );
    }
}

static void inquiry( int ha, int t, int lun )
{
    SRB_EXEC    s;
    BYTE        b[36];
    int         i;

    memset( &s, 0, sizeof( s ) );
    memset( b, 0xEE, sizeof( b ) );
    s.Cmd = 2;
    s.HaId = (BYTE)ha;
    s.Flags = 0x08;
    s.Target = (BYTE)t;
    s.Lun = (BYTE)lun;
    s.BufLen = sizeof( b );
    s.BufPointer = b;
    s.SenseLen = 14;
    s.CDBLen = 6;
    s.CDB[0] = 0x12;
    /* T130.MPD sends no IDENTIFY message: CDB byte 1 is how the LUN reaches the target. */
    s.CDB[1] = (BYTE)(lun << 5);
    s.CDB[4] = sizeof( b );
    send_srb( &s );
    wait_srb( &s.Status );
    say( "%d:%d:%d st %02X ha %02X tg %02X ", ha, t, lun, s.Status, s.HaStat, s.TargStat );
    if( s.Status == 1 ) {
        say( "qual %d type %02X rmb %d ver %02X fmt %02X len %d '", b[0] >> 5, b[0] & 31,
             b[1] >> 7, b[2], b[3], b[4] );
        for( i = 8; i < 36; ++i ) {
            say( "%c", b[i] >= 32 && b[i] < 127 ? b[i] : '.' );
        }
        say( "'\n   " );
        for( i = 0; i < 36; ++i ) {
            say( "%02X%s", b[i], i == 7 || i == 15 || i == 31 ? " " : "" );
        }
    } else {
        say( "sense" );
        for( i = 0; i < 14; ++i ) {
            say( " %02X", s.Sense[i] );
        }
    }
    say( "\n" );
}

int main( int argc, char **argv )
{
    HINSTANCE   dll;
    ASPI_INFO   info;
    SRB_HAINQ   h;
    DWORD       r;
    int         n;
    int         i;
    int         lun;

    out = fopen( "C:\\LUNSCAN.TXT", "w" );
    if( out == NULL ) {
        return( 1 );
    }
    dll = LoadLibrary( "WNASPI32.DLL" );
    info = dll ? (ASPI_INFO)GetProcAddress( dll, "GetASPI32SupportInfo" ) : NULL;
    send_srb = dll ? (ASPI_SEND)GetProcAddress( dll, "SendASPI32Command" ) : NULL;
    if( info == NULL || send_srb == NULL ) {
        say( "WNASPI32.DLL or its entry points missing\n" );
        return( 1 );
    }
    r = info();
    n = (int)(r & 0xFF);
    say( "ASPI status %02X, %d adapter(s)\n", (int)((r >> 8) & 0xFF), n );
    if( argc < 3 ) {
        for( i = 0; i < n; ++i ) {
            memset( &h, 0, sizeof( h ) );
            h.HaId = (BYTE)i;
            send_srb( &h );
            say( "ha %d id %d mgr '%.16s' adapter '%.16s'\n", i, h.HA_SCSI_ID, h.HA_ManagerId,
                 h.HA_Identifier );
        }
        return( 0 );
    }
    for( i = 2; i < argc; ++i ) {
        for( lun = 0; lun < 8; ++lun ) {
            inquiry( atoi( argv[1] ), atoi( argv[i] ), lun );
        }
    }
    fclose( out );
    return( 0 );
}
