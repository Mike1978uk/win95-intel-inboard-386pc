/* CORELXT - makes a Corel LS2000 BIOS 1.65 start on an IBM XT.
 *
 * CORELXT old.bin new.bin   patches a copy of the ROM's 8 KB, to be written to a new EPROM
 *
 * The BIOS waits by watching the PC's tick count at 40:6C, but an IBM XT calls card BIOSes with
 * the timer interrupt still masked, so the count never moves. The patch unmasks the timer and
 * lets interrupts in before the first wait. The code goes into the ROM's empty space.
 *
 * MIT licence. Not a Corel product, and no part of their ROM is in this file. */
#include <stdio.h>
#include <string.h>

#define SIZE  8192
#define HOOK  0x0104
#define FREE  0x16A8
#define SPARE 0x16B7

static unsigned char rom[SIZE + 1];

/* in al,21h / and al,0FEh / out 21h,al / sti, then the hook's own three pushes, and back */
static unsigned char code[] = { 0x50, 0xE4, 0x21, 0x24, 0xFE, 0xE6, 0x21, 0xFB, 0x58,
                                0x50, 0x57, 0x56, 0xE9, 0x50, 0xEA };
static unsigned char hook[] = { 0xE9, 0xA1, 0x15 };

static unsigned char sum( void )
{
    unsigned char s = 0;
    int i;

    for( i = 0; i < SIZE; ++i ) s += rom[i];
    return( s );
}

int main( int argc, char **argv )
{
    FILE *f;
    int i;

    if( argc != 3 ) { printf( "CORELXT old.bin new.bin\nPatches a copy of a Corel LS2000 BIOS 1.65 (8 KB) for an IBM XT.\n" ); return( 1 ); }
    f = fopen( argv[1], "rb" );
    if( !f ) { printf( "Cannot open %s\n", argv[1] ); return( 1 ); }
    i = fread( rom, 1, SIZE + 1, f );
    fclose( f );
    if( i == SIZE && memcmp( rom + HOOK, hook, 3 ) == 0 ) { printf( "This copy is patched already.\n" ); return( 1 ); }
    /* The three pushes and the tick wait after them, and the version text */
    if( i != SIZE || sum() != 0 || memcmp( rom + HOOK, "\x50\x57\x56\x1E\x52\x9C", 6 ) != 0
        || memcmp( rom + 0x115, "\xB8\x6C\x00", 3 ) != 0 ) {
        printf( "Not a good copy of Corel LS2000 BIOS 1.65. Nothing written.\n" );
        return( 1 );
    }
    for( i = FREE; i <= SPARE; ++i ) if( rom[i] ) { printf( "The space for the patch is in use. Nothing written.\n" ); return( 1 ); }
    memcpy( rom + FREE, code, sizeof( code ) );
    memcpy( rom + HOOK, hook, 3 );
    rom[SPARE] = -sum();
    f = fopen( argv[2], "rb" );
    if( f ) { fclose( f ); printf( "%s exists already. Nothing written.\n", argv[2] ); return( 1 ); }
    f = fopen( argv[2], "wb" );
    if( !f || fwrite( rom, 1, SIZE, f ) != SIZE || fclose( f ) ) { printf( "Cannot write %s\n", argv[2] ); return( 1 ); }
    printf( "%s written. Keep the original ROM.\n", argv[2] );
    return( 0 );
}
