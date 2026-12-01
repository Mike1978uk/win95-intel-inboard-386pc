/* M8MEM.EXE - every VMM counter Windows 95 keeps (System Monitor's Memory Manager
 * set: page-ins and page-outs, free, locked, swap file in use, disk cache, ...)
 * appended to C:\M8MEM.TXT as one labelled block, so the same reading can be taken
 * on the bed and on the card before and after a run.
 *
 *   M8MEM <label>
 *
 * The counters are 4 KB pages unless named as bytes. A window program: a Win32
 * console on Windows 95 is a DOS VM.
 *
 * Build: wcl386 -q -bt=nt -l=nt_win -ox -fe=M8MEM.EXE M8MEM.C advapi32.lib
 */

#include <windows.h>
#include <stdio.h>
#include <string.h>

int PASCAL WinMain( HINSTANCE inst, HINSTANCE prev, LPSTR cmd, int show )
{
    HKEY        start;
    HKEY        data;
    FILE        *f;
    char        name[128];
    DWORD       nlen;
    DWORD       v;
    DWORD       vlen;
    DWORD       type;
    DWORD       i;
    SYSTEMTIME  st;

    f = fopen( "C:\\M8MEM.TXT", "a" );
    if( f == NULL ) {
        return( 1 );
    }
    GetLocalTime( &st );
    fprintf( f, "== %s  %02d:%02d:%02d\n", cmd[0] ? cmd : "-", st.wHour, st.wMinute, st.wSecond );
    /* StatData reports a counter only once StartStat has been read for it. */
    if( RegOpenKeyEx( HKEY_DYN_DATA, "PerfStats\\StartStat", 0, KEY_READ, &start ) == ERROR_SUCCESS ) {
        for( i = 0; ; ++i ) {
            nlen = sizeof( name );
            vlen = sizeof( v );
            if( RegEnumValue( start, i, name, &nlen, NULL, &type, (BYTE *)&v, &vlen ) != ERROR_SUCCESS ) {
                break;
            }
        }
        RegCloseKey( start );
    }
    if( RegOpenKeyEx( HKEY_DYN_DATA, "PerfStats\\StatData", 0, KEY_READ, &data ) != ERROR_SUCCESS ) {
        fprintf( f, "no PerfStats\n\n" );
        fclose( f );
        return( 1 );
    }
    for( i = 0; ; ++i ) {
        nlen = sizeof( name );
        vlen = sizeof( v );
        v = 0;
        if( RegEnumValue( data, i, name, &nlen, NULL, &type, (BYTE *)&v, &vlen ) != ERROR_SUCCESS ) {
            break;
        }
        if( strncmp( name, "VMM\\", 4 ) == 0 ) {
            fprintf( f, "%-28s %lu\n", name, v );
        }
    }
    RegCloseKey( data );
    fprintf( f, "\n" );
    fclose( f );
    return( 0 );
}
