/* M8FINE.EXE [ms] [log] [all] - asks the Mach8 display driver, every ms milliseconds
   (default 250) while there is work, to send the still parts of the 16 bpp screen again with the fine (R2)
   dither instead of the 4x4 matrix (escape 4D42h, fb16.c m8_fb16_refine). The driver does
   nothing until the screen has been still for ~0.4 s, and a call sends at most ~25 ms of
   pixels. It runs at idle priority, so only when nothing else is running. Once a whole pass finds nothing to do it asks once a second. Exits at once when
   the screen is not 16 bpp. With "log", appends each call that did something to
   C:\M8FINE.TXT; with "all", every call and the escape's result. For the StartUp group.
   With M8FINE.VXD in SYSTEM, once a pass finds nothing to do it asks no more: it sleeps
   on an event the driver sets, through the VxD, when it next draws. Without it, once a second.
   Build: wcl386 -q -bt=nt -l=nt_win -ox -fe=M8FINE.EXE M8FINE.C */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ESC_FB16FINE    0x4D42

typedef HANDLE (WINAPI *OPENVXD)( HANDLE );

/* The event M8FINE.VXD sets when the driver draws after a finished pass, or NULL. */
static HANDLE wake_event( void )
{
    HANDLE  vxd = CreateFile( "\\\\.\\M8FINE.VXD", 0, 0, NULL, 0, 0, NULL );
    HANDLE  ev;
    DWORD   r0;
    DWORD   n;
    /* KERNEL32 exports OpenVxDHandle by name only on Windows 95 */
    OPENVXD open_vxd = (OPENVXD)GetProcAddress( GetModuleHandle( "KERNEL32" ), "OpenVxDHandle" );

    if( vxd == INVALID_HANDLE_VALUE || open_vxd == NULL ) {
        return( NULL );
    }
    ev = CreateEvent( NULL, FALSE, FALSE, NULL );
    r0 = ev != NULL ? (DWORD)open_vxd( ev ) : 0;
    if( r0 == 0 || !DeviceIoControl( vxd, 1, &r0, sizeof( r0 ), NULL, 0, &n, NULL ) ) {
        return( NULL );
    }
    return( ev );
}

int PASCAL WinMain( HINSTANCE inst, HINSTANCE prev, LPSTR cmd, int show )
{
    DWORD   out[4];
    int     ms = atoi( cmd ) > 0 ? atoi( cmd ) : 250;
#ifdef M8FINE_LOG
    int     log = 1;
#else
    int     log = strstr( cmd, "log" ) != NULL;
#endif
    int     all = strstr( cmd, "all" ) != NULL;
    HDC     dc = GetDC( NULL );
    HANDLE  ev = wake_event();
    DWORD   wake = ev != NULL;
    FILE    *o;
    int     r;

    (void)inst; (void)prev; (void)show;
    /* Refining takes the bus, so it runs only when no other thread wants the CPU: a
     * program busy off the screen (memory bitmaps, the pointer) leaves the screen still
     * but must not share the bus with it. */
    SetPriorityClass( GetCurrentProcess(), IDLE_PRIORITY_CLASS );
    SetThreadPriority( GetCurrentThread(), THREAD_PRIORITY_IDLE );
    for( ;; ) {
        memset( out, 0, sizeof( out ) );
        r = ExtEscape( dc, ESC_FB16FINE, sizeof( wake ), (LPCSTR)&wake, sizeof( out ), (LPSTR)out );
        if( ( all || ( log && ( out[0] != 0 || out[1] != 0 ) ) ) &&
            ( o = fopen( "C:\\M8FINE.TXT", "a" ) ) != NULL ) {
            fprintf( o, "%lu ms: escape %d, sent %lu px, %lu pieces fine, %lu rows%s\n", GetTickCount(),
                     r, out[0], out[1], out[2], out[3] == 2 ? ", pass done, waiting" : out[3] ? ", pass done" : "" );
            fclose( o );
        }
        if( r <= 0 ) {
            break;
        }
        if( out[3] == 2 ) {
            WaitForSingleObject( ev, INFINITE );
        } else {
            Sleep( out[3] ? 1000 : ms );
        }
    }
    ReleaseDC( NULL, dc );
    return( 0 );
}
