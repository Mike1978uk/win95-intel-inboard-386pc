/* M8VBT.EXE - what DirectDraw's vertical blank calls report under the running display driver.
 * Normal cooperative level: no mode change, nothing to exit.
 *
 *   M8VBT <label>   appends one line to C:\M8VBT.TXT and exits (about 5 s)
 *
 * The line: label, the rate of WaitForVerticalBlank(DDWAITVB_BLOCKBEGIN) over 120 calls (Hz;
 * the refresh of the picture if the driver reports its own blank), the same for BLOCKEND over
 * 60, and the share of GetVerticalBlankStatus calls over one second that report a blank. Then
 * BLOCKEND call times: shortest, longest, and how many took over 20 ms or 38 ms (the driver's
 * wait gives up at about 40 ms).
 *
 * Build: wcl386 -q -bt=nt -l=nt_win -ox -fe=M8VBT.EXE M8VBT.C
 */

#include <windows.h>
#include <stdio.h>
#include <ddraw.h>

typedef HRESULT (WINAPI *DDCREATE)( GUID FAR *, LPDIRECTDRAW FAR *, IUnknown FAR * );

static double secs( LARGE_INTEGER a, LARGE_INTEGER b, LARGE_INTEGER f )
{
    return( (double)( b.QuadPart - a.QuadPart ) / (double)f.QuadPart );
}

int PASCAL WinMain( HINSTANCE inst, HINSTANCE prev, LPSTR cmd, int show )
{
    HMODULE         lib = LoadLibrary( "DDRAW.DLL" );
    DDCREATE        create = lib == NULL ? NULL : (DDCREATE)GetProcAddress( lib, "DirectDrawCreate" );
    LPDIRECTDRAW    dd = NULL;
    LARGE_INTEGER   f, t0, t1;
    HRESULT         hr;
    FILE            *out;
    char            line[256];
    double          begin_hz = 0, end_hz = 0;
    long            polls = 0, in_vb = 0;
    double          e_min = 1e9, e_max = 0, e;
    int             e20 = 0, e38 = 0;
    int             i;

    (void)inst; (void)prev; (void)show;
    if( create == NULL || create( NULL, &dd, NULL ) != DD_OK ) {
        sprintf( line, "%s: DirectDrawCreate failed\n", cmd );
    } else if( ( hr = IDirectDraw_SetCooperativeLevel( dd, NULL, DDSCL_NORMAL ) ) != DD_OK ) {
        sprintf( line, "%s: SetCooperativeLevel %08lx\n", cmd, (unsigned long)hr );
    } else {
        QueryPerformanceFrequency( &f );
        hr = IDirectDraw_WaitForVerticalBlank( dd, DDWAITVB_BLOCKBEGIN, NULL );
        QueryPerformanceCounter( &t0 );
        for( i = 0; i < 120 && hr == DD_OK; ++i ) {
            hr = IDirectDraw_WaitForVerticalBlank( dd, DDWAITVB_BLOCKBEGIN, NULL );
        }
        QueryPerformanceCounter( &t1 );
        if( hr == DD_OK ) {
            begin_hz = 120.0 / secs( t0, t1, f );
        }
        QueryPerformanceCounter( &t0 );
        for( i = 0; i < 60 && hr == DD_OK; ++i ) {
            LARGE_INTEGER   a, b;

            QueryPerformanceCounter( &a );
            hr = IDirectDraw_WaitForVerticalBlank( dd, DDWAITVB_BLOCKEND, NULL );
            QueryPerformanceCounter( &b );
            e = secs( a, b, f ) * 1000.0;
            e_min = e < e_min ? e : e_min;
            e_max = e > e_max ? e : e_max;
            e20 += e > 20.0;
            e38 += e > 38.0;
        }
        QueryPerformanceCounter( &t1 );
        if( hr == DD_OK ) {
            end_hz = 60.0 / secs( t0, t1, f );
        }
        QueryPerformanceCounter( &t0 );
        do {
            BOOL vb = FALSE;

            if( IDirectDraw_GetVerticalBlankStatus( dd, &vb ) != DD_OK ) {
                break;
            }
            ++polls;
            in_vb += vb != FALSE;
            QueryPerformanceCounter( &t1 );
        } while( secs( t0, t1, f ) < 1.0 );
        sprintf( line, "%s: BLOCKBEGIN %.1f Hz, BLOCKEND %.1f Hz, in blank %ld of %ld polls (hr %08lx);"
                 " BLOCKEND calls %.1f-%.1f ms, %d over 20, %d over 38\n",
                 cmd, begin_hz, end_hz, in_vb, polls, (unsigned long)hr, e_min, e_max, e20, e38 );
    }
    if( dd != NULL ) {
        IDirectDraw_Release( dd );
    }
    out = fopen( "C:\\M8VBT.TXT", "a" );
    if( out != NULL ) {
        fputs( line, out );
        fclose( out );
    }
    return( 0 );
}
