/* BSMINST: install or remove the BlueSCSI port monitor (BSMON.DLL) on Windows 95.
 *
 *   BSMINST            copy BSMON.DLL from this folder to SYSTEM and register it
 *   BSMINST -remove    unregister it (the printer using BLUESCSI: must be deleted first)
 *   BSMINST -printer "name"
 *                      add a printer `name` on BLUESCSI: with the DeskJet 500C driver: the
 *                      card's firmware converts DeskJet 500C PCL only
 *
 * AddMonitor loads the DLL into the spooler at once: no restart. Then Add Printer
 * offers the BLUESCSI: port. Result in C:\BSMINST.TXT.
 *
 * Build: wcl386 -bt=nt -l=nt -os -s -fe=BSMINST.EXE BSMINST.C winspool.lib */
#include <windows.h>
#include <winspool.h>
#include <stdio.h>
#include <string.h>

#define MON_NAME    "BlueSCSI Port"

int main( int argc, char **argv )
{
    char            src[MAX_PATH];
    char            dst[MAX_PATH];
    char            *slash;
    MONITOR_INFO_2A mi;
    FILE            *out = fopen( "C:\\BSMINST.TXT", "w" );
    int             ok;

    if( argc > 2 && stricmp( argv[1], "-printer" ) == 0 ) {
        PRINTER_INFO_2A pi;
        HANDLE          h;

        memset( &pi, 0, sizeof( pi ) );
        pi.pPrinterName = argv[2];
        pi.pPortName = "BLUESCSI:";
        pi.pDriverName = "HP DeskJet 500C Printer";
        pi.pPrintProcessor = "WinPrint";
        h = AddPrinterA( NULL, 2, (LPBYTE)&pi );
        fprintf( out, "AddPrinter %s: %s (error %lu)\n", argv[2], h ? "done" : "failed", h ? 0 : GetLastError() );
        if( h )
            ClosePrinter( h );
        fclose( out );
        return( h == NULL );
    }
    if( argc > 1 && stricmp( argv[1], "-remove" ) == 0 ) {
        ok = DeleteMonitorA( NULL, NULL, MON_NAME );
        fprintf( out, "DeleteMonitor: %s (error %lu)\n", ok ? "done" : "failed", ok ? 0 : GetLastError() );
        fclose( out );
        return( !ok );
    }
    GetModuleFileName( NULL, src, sizeof( src ) );
    slash = strrchr( src, '\\' );
    strcpy( slash ? slash + 1 : src, "BSMON.DLL" );
    GetSystemDirectory( dst, sizeof( dst ) );
    strcat( dst, "\\BSMON.DLL" );
    ok = CopyFile( src, dst, FALSE );
    fprintf( out, "copy %s to %s: %s (error %lu)\n", src, dst, ok ? "done" : "failed", ok ? 0 : GetLastError() );
    if( ok ) {
        mi.pName = MON_NAME;
        mi.pEnvironment = "Windows 4.0";    /* Win95 refuses NULL here (error 1805) */
        mi.pDLLName = "BSMON.DLL";
        ok = AddMonitorA( NULL, 2, (LPBYTE)&mi );
        fprintf( out, "AddMonitor: %s (error %lu)\n", ok ? "done" : "failed", ok ? 0 : GetLastError() );
    }
    fclose( out );
    return( !ok );
}
