/* BSMINST: install or remove the BlueSCSI port monitor (BSMON.DLL) on Windows 95.
 *
 *   BSMINST            copy BSMON.DLL from this folder to SYSTEM and register it
 *   BSMINST -remove    unregister it (the printer using BLUESCSI: must be deleted first)
 *   BSMINST -printer "name" [port] [driver]
 *                      add a printer `name`; default BLUESCSI: with the DeskJet 500C driver, the
 *                      only PCL the card's firmware converts. DOCK: takes any driver.
 *   BSMINST -driver "model" FILE.DRV
 *                      copy a Windows 95 UNIDRV minidriver (from the Win95 CD) from this folder to
 *                      SYSTEM and register it as `model`; UNIDRV.DLL must already be installed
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
        pi.pPortName = argc > 3 ? argv[3] : "BLUESCSI:";
        pi.pDriverName = argc > 4 ? argv[4] : "HP DeskJet 500C Printer";
        pi.pPrintProcessor = "WinPrint";
        h = AddPrinterA( NULL, 2, (LPBYTE)&pi );
        fprintf( out, "AddPrinter %s: %s (error %lu)\n", argv[2], h ? "done" : "failed", h ? 0 : GetLastError() );
        if( h )
            ClosePrinter( h );
        fclose( out );
        return( h == NULL );
    }
    if( argc > 3 && stricmp( argv[1], "-driver" ) == 0 ) {
        DRIVER_INFO_3A  di;
        char            deps[MAX_PATH];
        int             n;

        GetModuleFileName( NULL, src, sizeof( src ) );
        slash = strrchr( src, '\\' );
        strcpy( slash ? slash + 1 : src, argv[3] );
        GetSystemDirectory( dst, sizeof( dst ) );
        strcat( dst, "\\" );
        strcat( dst, argv[3] );
        ok = CopyFile( src, dst, FALSE );
        fprintf( out, "copy %s to %s: %s (error %lu)\n", src, dst, ok ? "done" : "failed", ok ? 0 : GetLastError() );
        if( ok ) {
            /* as Win95 registers its own UNIDRV minidrivers: the .DRV, then the shared engine */
            n = sprintf( deps, "%s", argv[3] ) + 1;
            n += sprintf( deps + n, "UNIDRV.DLL" ) + 1;
            n += sprintf( deps + n, "UNIDRV.HLP" ) + 1;
            n += sprintf( deps + n, "ICONLIB.DLL" ) + 1;
            deps[n] = 0;
            memset( &di, 0, sizeof( di ) );
            di.cVersion = 0x400;
            di.pName = argv[2];
            di.pEnvironment = "Windows 4.0";
            di.pDriverPath = argv[3];
            di.pDataFile = argv[3];
            di.pConfigFile = argv[3];
            di.pHelpFile = "UNIDRV.HLP";
            di.pDependentFiles = deps;
            di.pDefaultDataType = "EMF";
            ok = AddPrinterDriverA( NULL, 3, (LPBYTE)&di );
            fprintf( out, "AddPrinterDriver %s: %s (error %lu)\n", argv[2], ok ? "done" : "failed", ok ? 0 : GetLastError() );
        }
        fclose( out );
        return( !ok );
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
