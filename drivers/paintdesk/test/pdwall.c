/* PDWALL <file.bmp>: shows a wallpaper until the next restart, to compare with the painted desktop.
 * PDWALL alone removes it. Nothing is written to the registry. */
#include <windows.h>

void entry( void )
{
    char *p = GetCommandLineA();
    while( *p && *p != ' ' ) p++;
    while( *p == ' ' ) p++;
    ExitProcess( !SystemParametersInfoA( SPI_SETDESKWALLPAPER, 0, p, 0 ) );
}
