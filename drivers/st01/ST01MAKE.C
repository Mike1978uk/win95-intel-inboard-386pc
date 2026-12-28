/* ST01MAKE.EXE - make ST01.MPD, a Windows 95 driver for the Seagate ST01/ST02 SCSI cards, from
 * Windows' own FD8XX.MPD. The same job as make_st01.py, for a PC without Python.
 *
 *   ST01MAKE [FD8XX.MPD [ST01.MPD]]        those names in the current directory if not given
 *
 * The Seagate chip has the registers 200h lower than the Future Domain chip FD8XX.MPD was written
 * for, so the high byte of each offset goes down by 2. The places are fixed, so only the exact
 * file they were found in is accepted, and the result is checked before it is written.
 *
 * Exit code: 0 made, 1 not made. Runs on an 8088, DOS 2 or later.
 * Build: build.ps1
 */
#include <stdio.h>
#include <string.h>

#define SIZE    8352u
#define CRC_IN  0x6154210CUL      /* FD8XX.MPD, Windows 95 retail and OSR1 */
#define CRC_OUT 0xE03011EAUL

/* The file's own checksum, in its PE header. */
#define SUM_AT  216u
static const unsigned char sum_new[4] = { 0x29, 0x0C, 0x01, 0x00 };

static const unsigned at[] = {
    592, 623, 658, 689, 695, 831, 837, 939, 1086, 1129, 1339, 1585, 1623,
    1644, 1810, 1887, 1907, 2036, 2204, 2248, 2357, 2377, 2591, 2613, 2893, 3061,
    3427, 3464, 3766, 4002, 4394, 4412, 4440, 4480, 4537, 5402, 5420, 5442, 5487
};

static unsigned char buf[SIZE + 1];

static unsigned long crc32( const unsigned char *p, unsigned n )
{
    static const unsigned long t[16] = {
        0x00000000UL, 0x1DB71064UL, 0x3B6E20C8UL, 0x26D930ACUL, 0x76DC4190UL, 0x6B6B51F4UL,
        0x4DB26158UL, 0x5005713CUL, 0xEDB88320UL, 0xF00F9344UL, 0xD6D6A3E8UL, 0xCB61B38CUL,
        0x9B64C2B0UL, 0x86D3D2D4UL, 0xA00AE278UL, 0xBDBDF21CUL
    };
    unsigned long c = 0xFFFFFFFFUL;

    while( n-- ) {
        c ^= *p++;
        c = (c >> 4) ^ t[(unsigned)c & 15];
        c = (c >> 4) ^ t[(unsigned)c & 15];
    }
    return( ~c );
}

static int fail( const char *what, const char *name )
{
    printf( "%s%s\nNothing was made.\n", what, name );
    return( 1 );
}

int main( int argc, char **argv )
{
    const char *in = argc > 1 ? argv[1] : "FD8XX.MPD";
    const char *out = argc > 2 ? argv[2] : "ST01.MPD";
    FILE       *f;
    unsigned    i, n;

    puts( "ST01MAKE - Windows 95 driver for the Seagate ST01/ST02" );
    if( argc > 3 || in[0] == '/' || in[0] == '-' ) {
        puts( "ST01MAKE [FD8XX.MPD [ST01.MPD]]\n\nFD8XX.MPD comes from your own Windows 95 CD. See README.md." );
        return( 1 );
    }

    f = fopen( in, "rb" );
    if( !f ) return( fail( "Cannot open ", in ) );
    n = fread( buf, 1, sizeof( buf ), f );
    fclose( f );
    if( n != SIZE || crc32( buf, SIZE ) != CRC_IN )
        return( fail( "Not the FD8XX.MPD of the first Windows 95 (8,352 bytes): ", in ) );

    for( i = 0; i < sizeof( at ) / sizeof( at[0] ); i++ ) buf[at[i]] -= 2;
    memcpy( buf + SUM_AT, sum_new, sizeof( sum_new ) );
    if( crc32( buf, SIZE ) != CRC_OUT ) return( fail( "The changed driver failed its check.", "" ) );

    /* Also stops the original being overwritten. */
    f = fopen( out, "rb" );
    if( f ) {
        fclose( f );
        return( fail( "Already there, delete or rename it first: ", out ) );
    }
    f = fopen( out, "wb" );
    if( !f ) return( fail( "Cannot write ", out ) );
    n = fwrite( buf, 1, SIZE, f );
    if( fclose( f ) != 0 || n != SIZE ) {
        remove( out );
        return( fail( "Disk full or write error: ", out ) );
    }

    memset( buf, 0, sizeof( buf ) );
    f = fopen( out, "rb" );
    n = f ? fread( buf, 1, sizeof( buf ), f ) : 0;
    if( f ) fclose( f );
    if( n != SIZE || crc32( buf, SIZE ) != CRC_OUT ) {
        remove( out );
        return( fail( "Read back wrong: ", out ) );
    }
    printf( "Made %s. Install it with ST01.INF: Add New Hardware, SCSI controllers, Have Disk.\n", out );
    return( 0 );
}
