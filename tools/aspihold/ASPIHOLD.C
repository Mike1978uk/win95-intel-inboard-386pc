/* ASPIHOLD drop|exit|hold [ha t] - what Windows 95 does when a program lets go of an ASPI command it
 * has not finished with. Reads the disk only.
 *   drop   queue 8 reads, write A5h over the command blocks still pending, as reused memory would, end
 *   exit   queue 8 reads and end at once
 *   hold   queue the same 8 reads, wait for every one, end
 * Neither drop nor exit crashed the emulated PC: WNASPI32.DLL queues commands and hands APIX.VXD one at a
 * time. To test APIX itself, let go of one command that a device answers late.
 * Result in C:\ASPIHOLD.TXT, written before the program ends. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#pragma pack(1)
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

#define N       8
#define SECTORS 64

static SRB_EXEC srb[N];
static BYTE     data[N][SECTORS * 512];
static DWORD    (__cdecl *send_srb)( void * );

static void fill( SRB_EXEC *s, int ha, int t, BYTE *b, DWORD len, int cdblen )
{
    memset( s, 0, sizeof( *s ) );
    s->Cmd = 2;
    s->HaId = (BYTE)ha;
    s->Flags = 0x08;
    s->Target = (BYTE)t;
    s->BufLen = len;
    s->BufPointer = b;
    s->SenseLen = 14;
    s->CDBLen = (BYTE)cdblen;
}

static int done( SRB_EXEC *s )
{
    return( *(volatile BYTE *)&s->Status != 0 );
}

static int is_disk( int ha, int t )
{
    fill( &srb[0], ha, t, data[0], 36, 6 );
    srb[0].CDB[0] = 0x12;
    srb[0].CDB[4] = 36;
    send_srb( &srb[0] );
    while( !done( &srb[0] ) ) Sleep( 10 );
    return( srb[0].Status == 1 && data[0][0] == 0 );
}

int main( int argc, char **argv )
{
    HINSTANCE dll = LoadLibrary( "WNASPI32.DLL" );
    FILE      *f = fopen( "C:\\ASPIHOLD.TXT", "a" );
    int       drop, leave, ha = -1, t = -1, i, pending = 0, ok = 0;

    if( f == NULL || argc < 2 || dll == NULL ) return( 1 );
    drop = argv[1][0] == 'd';
    leave = argv[1][0] == 'e';
    send_srb = (DWORD (__cdecl *)( void * ))GetProcAddress( dll, "SendASPI32Command" );
    if( argc >= 4 ) {
        ha = atoi( argv[2] );
        t = atoi( argv[3] );
    } else {
        for( i = 0; i < 32 && ha < 0; i++ ) {
            if( is_disk( i / 8, i % 8 ) ) {
                ha = i / 8;
                t = i % 8;
            }
        }
    }
    fprintf( f, "%s: disk %d:%d\n", argv[1], ha, t );
    if( ha < 0 ) return( 1 );
    for( i = 0; i < N; i++ ) {
        fill( &srb[i], ha, t, data[i], SECTORS * 512, 10 );
        srb[i].CDB[0] = 0x28;
        srb[i].CDB[4] = (BYTE)(i * 16);     /* far apart, so the disk cannot answer at once */
        srb[i].CDB[8] = SECTORS;
    }
    for( i = 0; i < N; i++ ) send_srb( &srb[i] );
    for( i = 0; i < N; i++ ) pending += !done( &srb[i] );
    if( drop || leave ) {
        /* Not zeros: address 0 is readable in ring 0, so a zeroed pointer does not fault. */
        for( i = 0; drop && i < N; i++ ) if( !done( &srb[i] ) ) memset( &srb[i], 0xA5, sizeof( srb[i] ) );
        fprintf( f, "%d of %d pending, let go\n", pending, N );
        fclose( f );
        return( 0 );
    }
    for( i = 0; i < N; i++ ) {
        while( !done( &srb[i] ) ) Sleep( 10 );
        ok += srb[i].Status == 1;
    }
    fprintf( f, "%d of %d pending, all waited for, %d good\n", pending, N, ok );
    fclose( f );
    return( 0 );
}
