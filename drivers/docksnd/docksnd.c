/* DOCKSND.DRV - a Windows 95 wave-out device on the BlueSCSI USB dock's sound chip (#50).
 *
 * DOCKSND.VXD does the SCSI work: it holds an 8 KB ring and moves it to the BlueSCSI through
 * DAYNAIOS's ring-0 API, without waiting. This driver loads it through VXDLDR and only hands it
 * the application's buffers: a write takes as much as the ring has room for and returns at once.
 * A background task (mmTaskCreate) feeds the queued buffers; when the ring is full it sleeps on a
 * one-shot timer. A buffer is returned (WOM_DONE) once the VxD has taken all of it: up to about
 * 2 s before it is heard at 11 kHz (the ring plus the BlueSCSI's 16 KB).
 *
 * Formats up to 22,050 bytes a second; the wave mapper converts anything else. */

#include <windows.h>
#include <mmsystem.h>
#include <string.h>
#include <dos.h>

#define WODM_GETNUMDEVS   3
#define WODM_GETDEVCAPS   4
#define WODM_OPEN         5
#define WODM_CLOSE        6
#define WODM_WRITE        9
#define WODM_PAUSE        10
#define WODM_RESTART      11
#define WODM_RESET        12
#define WODM_GETPOS       13
#define WODM_GETVOLUME    16
#define WODM_SETVOLUME    17
#define WODM_BREAKLOOP    20

#define MAX_BYTES_PER_SEC 22050L
#define VXDLDR_ID         0x0027
#define ASK_MS            500             /* longest wait for the BlueSCSI's answer on open */
#define OUT_DOCK          1               /* outputs, as the BlueSCSI reports them (1Ch 40h byte 54) */
#define OUT_HEADSET       4               /* a headset is chosen and, as far as is known, there */
#define OUT_AWAY          0x20            /* a headset is chosen and cannot play yet: not there, or still connecting */
#define CHUNK             0x4000          /* most handed to the VxD per call */

typedef struct {
    HWAVE                 hWave;
    const WAVEFORMAT FAR *lpFormat;
    DWORD                 dwCallback;
    DWORD                 dwInstance;
} OPENDESC;

typedef void (CALLBACK *TASKPROC)( DWORD );
extern BOOL WINAPI DriverCallback( DWORD dwCallback, UINT uFlags, HANDLE hDevice, UINT uMessage,
                                   DWORD dwUser, DWORD dwParam1, DWORD dwParam2 );
extern UINT WINAPI mmTaskCreate( TASKPROC lpfn, HTASK FAR *lph, DWORD dwInst );
extern UINT WINAPI mmTaskBlock( HTASK h );
extern BOOL WINAPI mmTaskSignal( HTASK h );

static DWORD     vxd;                /* DOCKSND.VXD protected-mode API, 0 if not loaded */
static WORD      r_ax, r_cx, r_dx;   /* its last answer */

static BOOL      open_now, paused, quit;
static HTASK     task;
static HWAVE     h_wave;
static DWORD     cb, cb_inst, cb_flags;
static LPWAVEHDR q_head, q_tail;
static DWORD     q_off;              /* bytes of q_head already taken */
static DWORD     q_sent;             /* bytes handed over since the device was opened or reset */
static DWORD     hold_until;         /* the last buffer is returned by then, played or not */
static WORD      block_align = 1, rate = 11025;
static volatile UINT timer;
static DWORD     volume = 0xFFFFFFFFL;  /* right, left */

/* AX function, CX, DX, ES:BX = data. */
static void vxd_call( WORD fn, WORD c_in, WORD d_in, void FAR *data )
{
    WORD sg = FP_SEG( data ), of = FP_OFF( data ), a, c, d;
    _asm {
        push  es
        mov   es, sg
        mov   bx, of
        mov   ax, fn
        mov   cx, c_in
        mov   dx, d_in
        call  dword ptr vxd
        pop   es
        mov   a, ax
        mov   c, cx
        mov   d, dx
    }
    r_ax = a; r_cx = c; r_dx = d;
}

/* INT 2Fh AX=1684h: a VxD's protected-mode entry, by ID or (BX = 0) by 8-character name. */
static DWORD vxd_entry( WORD id, const char FAR *name )
{
    WORD sg = FP_SEG( name ), of = FP_OFF( name ), es_out = 0, di_out = 0;
    _asm {
        push  es
        push  di
        mov   es, sg
        mov   di, of
        mov   bx, id
        mov   ax, 1684h
        int   2Fh
        mov   es_out, es
        mov   di_out, di
        pop   di
        pop   es
    }
    return( ((DWORD)es_out << 16) | di_out );
}

/* Loads DOCKSND.VXD from the system directory through VXDLDR (function 1, DS:DX = path). */
static void load_vxd( void )
{
    static char path[144];
    static const char name[8] = { 'D', 'O', 'C', 'K', 'S', 'N', 'D', ' ' };
    DWORD ldr;
    WORD  n, fail = 0;

    vxd = vxd_entry( 0, name );
    if( vxd ) return;
    ldr = vxd_entry( VXDLDR_ID, name );
    if( !ldr ) return;
    n = GetSystemDirectory( path, sizeof( path ) - 16 );
    lstrcpy( path + n, "\\DOCKSND.VXD" );
    _asm {
        lea   dx, path
        mov   ax, 1
        call  dword ptr ldr
        sbb   ax, ax
        mov   fail, ax
    }
    if( !fail ) vxd = vxd_entry( 0, name );
}

static void notify( UINT msg, DWORD p1 )
{
    if( cb_flags ) DriverCallback( cb, HIWORD( cb_flags ), (HANDLE)h_wave, msg, cb_inst, p1, 0 );
}

static void finish( LPWAVEHDR h )
{
    h->dwFlags &= ~WHDR_INQUEUE;
    h->dwFlags |= WHDR_DONE;
    notify( WOM_DONE, (DWORD)h );
}

void CALLBACK __loadds wake( UINT id, UINT msg, DWORD user, DWORD r1, DWORD r2 )
{
    timer = 0;
    if( task ) mmTaskSignal( task );
}

/* Bytes handed over and not yet heard. */
static DWORD unplayed( void )
{
    DWORD played;
    vxd_call( 3, 0, 0, NULL );
    played = (((DWORD)r_dx << 16) | r_ax) * block_align;
    return( q_sent > played ? q_sent - played : 0 );
}

/* 3 s over what is left to play: a BlueSCSI that stopped answering must not hold the program. */
static void set_hold( void )
{
    hold_until = GetTickCount() + unplayed() / block_align * 1000 / rate + 3000;
}

/* ms until a full ring is worth looking at again. The VxD empties it 2 or 4 KB at a time, so with a
 * look every 2 KB of playing it never runs dry. */
static WORD ring_nap( void )
{
    DWORD ms = 2048L * 1000 / ((DWORD)rate * block_align);
    return( ms < 50 ? 50 : ms > 250 ? 250 : (WORD)ms );
}

/* Hands queued buffers to the VxD until its ring is full, then sleeps while some of it plays. A buffer goes back to
 * the program once handed over, so that seconds of sound can be queued ahead; the last one only when
 * it has been heard, because the program may then open the device again, which drops what is left. */
void CALLBACK __loadds mover( DWORD inst )
{
    WORD nap;

    task = GetCurrentTask();
    while( !quit ) {
        nap = 50;
        while( q_head && !paused ) {
            LPWAVEHDR h = q_head;
            if( q_off >= h->dwBufferLength ) {
                if( !h->lpNext && unplayed() && (long)(GetTickCount() - hold_until) < 0 ) break;
                q_head = h->lpNext;
                if( !q_head ) q_tail = NULL;
                q_off = 0;
                finish( h );
                continue;
            }
            {
            char __huge *p = (char __huge *)h->lpData + q_off;
            DWORD left = h->dwBufferLength - q_off;
            WORD  n = left > CHUNK ? CHUNK : (WORD)left;
            if( (DWORD)FP_OFF( p ) + n > 0x10000L ) n = (WORD)(0x10000L - FP_OFF( p ));
            vxd_call( 2, n, 0, (void FAR *)p );
            q_off += r_ax;
            q_sent += r_ax;
            if( r_ax < n ) { nap = ring_nap(); break; }     /* ring full */
            if( q_off >= h->dwBufferLength ) set_hold();
            }
        }
        /* Marked before it is set: the wake-up can fire before timeSetEvent returns, and a mark
         * made after that would never be cleared, so no other wake-up would be set. */
        if( q_head && !paused && !timer ) {
            timer = 1;
            if( !timeSetEvent( nap, 10, (LPTIMECALLBACK)wake, 0, TIME_ONESHOT ) ) {
                timer = 0;
                mmTaskSignal( task );           /* no timer to be had: ask again */
                Yield();
            }
        }
        mmTaskBlock( task );
    }
    task = 0;
}

static void reset_queue( void )
{
    LPWAVEHDR h = q_head, next;
    q_head = q_tail = NULL;
    q_off = 0;
    q_sent = 0;
    while( h ) { next = h->lpNext; finish( h ); h = next; }
}

/* Whether to take a sound. While the chosen headset cannot play, an installed sound card comes before
 * the dock: declining makes the Sound Mapper use one, and only a PC without any gets the dock. The
 * headset is called for the sounds that follow. */
static BOOL output_ok( WORD out )
{
    if( (out & OUT_AWAY) && waveOutGetNumDevs() > 1 ) {
        vxd_call( 7, 0, 0, NULL );
        return( FALSE );
    }
    if( out & OUT_HEADSET ) return( TRUE );
    return( (out & OUT_DOCK) != 0 );
}

/* FALSE if there is nothing for this device to play to. The answer comes from the VxD's events,
 * which run while this loop calls into it. No answer (or an older DOCKSND.VXD) counts as TRUE: the
 * BlueSCSI plays to nothing at the right speed, so a wrong guess costs silence, not a stuck program. */
static BOOL output_there( void )
{
    DWORD t0;
    WORD  seq;

    vxd_call( 5, 0, 0, NULL );
    if( r_ax == 0xFFFF ) return( TRUE );
    seq = r_ax;
    vxd_call( 5, 1, 0, NULL );
    if( !r_dx ) return( FALSE );
    for( t0 = GetTickCount(); GetTickCount() - t0 < ASK_MS; ) {
        vxd_call( 5, 0, 0, NULL );
        if( r_ax != seq ) return( output_ok( r_cx ) );
    }
    return( TRUE );
}

static BOOL format_ok( const WAVEFORMAT FAR *f, WORD bits )
{
    return( f->wFormatTag == WAVE_FORMAT_PCM && (bits == 8 || bits == 16)
            && (f->nChannels == 1 || f->nChannels == 2)
            && f->nSamplesPerSec >= 8000 && f->nSamplesPerSec <= 44100
            && f->nAvgBytesPerSec <= MAX_BYTES_PER_SEC );
}

DWORD FAR PASCAL __export __loadds wodMessage( UINT id, UINT msg, DWORD user, DWORD p1, DWORD p2 )
{
    switch( msg ) {
    case WODM_GETNUMDEVS:
        return( vxd ? 1 : 0 );
    case WODM_GETDEVCAPS: {
        WAVEOUTCAPS caps;
        static const char nm[] = "BlueSCSI dock sound";
        int i;
        _fmemset( &caps, 0, sizeof( caps ) );
        caps.wMid = 1; caps.wPid = 1; caps.vDriverVersion = 0x0100;
        for( i = 0; nm[i] && i < MAXPNAMELEN - 1; i++ ) caps.szPname[i] = nm[i];
        caps.dwFormats = WAVE_FORMAT_1M08 | WAVE_FORMAT_1S08 | WAVE_FORMAT_1M16 | WAVE_FORMAT_2M08;
        caps.wChannels = 2;
        caps.dwSupport = WAVECAPS_VOLUME | WAVECAPS_LRVOLUME;
        if( (WORD)p2 > sizeof( caps ) ) p2 = sizeof( caps );
        _fmemcpy( (void FAR *)p1, &caps, (WORD)p2 );
        return( MMSYSERR_NOERROR );
    }
    case WODM_OPEN: {
        OPENDESC FAR *d = (OPENDESC FAR *)p1;
        const WAVEFORMAT FAR *f = d->lpFormat;
        WORD bits = ((const PCMWAVEFORMAT FAR *)f)->wBitsPerSample;
        if( !format_ok( f, bits ) ) return( WAVERR_BADFORMAT );
        if( p2 & WAVE_FORMAT_QUERY ) return( MMSYSERR_NOERROR );
        if( open_now ) return( MMSYSERR_ALLOCATED );
        if( !output_there() ) return( MMSYSERR_NODRIVER );
        vxd_call( 1, (WORD)f->nSamplesPerSec, (WORD)(bits | (f->nChannels << 8)), NULL );
        if( r_ax ) return( MMSYSERR_NOTENABLED );
        if( !task ) {
            quit = FALSE;
            if( mmTaskCreate( mover, NULL, 0 ) ) return( MMSYSERR_NOMEM );
        }
        open_now = TRUE; paused = FALSE;
        h_wave = d->hWave; cb = d->dwCallback; cb_inst = d->dwInstance; cb_flags = p2 & 0x00070000L;
        block_align = f->nBlockAlign; rate = (WORD)f->nSamplesPerSec;
        q_sent = 0;
        notify( WOM_OPEN, 0 );
        return( MMSYSERR_NOERROR );
    }
    case WODM_CLOSE:
        if( q_head ) return( WAVERR_STILLPLAYING );
        notify( WOM_CLOSE, 0 );
        open_now = FALSE;
        return( MMSYSERR_NOERROR );
    case WODM_WRITE: {
        LPWAVEHDR h = (LPWAVEHDR)p1;
        if( !(h->dwFlags & WHDR_PREPARED) ) return( WAVERR_UNPREPARED );
        if( h->dwFlags & WHDR_INQUEUE ) return( WAVERR_STILLPLAYING );
        h->dwFlags = (h->dwFlags & ~WHDR_DONE) | WHDR_INQUEUE;
        h->lpNext = NULL;
        if( q_tail ) q_tail->lpNext = h; else q_head = h;
        q_tail = h;
        if( task ) mmTaskSignal( task );
        return( MMSYSERR_NOERROR );
    }
    case WODM_PAUSE:
        paused = TRUE;
        vxd_call( 8, 1, 0, NULL );              /* seconds may be queued on the BlueSCSI */
        return( MMSYSERR_NOERROR );
    case WODM_RESTART:
        paused = FALSE;
        vxd_call( 8, 0, 0, NULL );
        set_hold();
        if( task ) mmTaskSignal( task );
        return( MMSYSERR_NOERROR );
    case WODM_RESET:
        reset_queue();
        vxd_call( 4, 0, 0, NULL );
        paused = FALSE;
        return( MMSYSERR_NOERROR );
    case WODM_GETVOLUME:
        *(DWORD FAR *)p1 = volume;
        return( MMSYSERR_NOERROR );
    case WODM_SETVOLUME:                        /* the BlueSCSI scales the sound, not this CPU */
        volume = p1;
        vxd_call( 6, LOWORD( p1 ) >> 8, HIWORD( p1 ) >> 8, NULL );
        return( MMSYSERR_NOERROR );
    case WODM_BREAKLOOP:
        return( MMSYSERR_NOERROR );
    case WODM_GETPOS: {
        LPMMTIME t = (LPMMTIME)p1;
        DWORD played;
        if( (WORD)p2 < sizeof( MMTIME ) ) return( MMSYSERR_INVALPARAM );
        vxd_call( 3, 0, 0, NULL );
        played = ((DWORD)r_dx << 16) | r_ax;
        if( t->wType == TIME_BYTES ) t->u.cb = played * block_align;
        else { t->wType = TIME_SAMPLES; t->u.sample = played; }
        return( MMSYSERR_NOERROR );
    }
    }
    return( MMSYSERR_NOTSUPPORTED );
}

LRESULT FAR PASCAL __export __loadds DriverProc( DWORD id, HDRVR hdrv, UINT msg, LPARAM p1, LPARAM p2 )
{
    switch( msg ) {
    case DRV_LOAD:
        load_vxd();
        return( 1 );
    case DRV_FREE: {
        /* Windows frees this code on return: the mover task and a wake-up still due must both be
         * finished with it first. Bounded, so a stuck task cannot hold up the shutdown. */
        DWORD t0 = GetTickCount();
        quit = TRUE;
        reset_queue();
        if( task ) mmTaskSignal( task );
        while( (task || timer) && GetTickCount() - t0 < 2000 ) Yield();
        Yield();                                /* the task's last instructions after it clears `task` */
        return( 1 );
    }
    case DRV_OPEN:
    case DRV_CLOSE:
    case DRV_ENABLE:
    case DRV_DISABLE:
        return( 1 );
    case DRV_QUERYCONFIGURE:
        return( 0 );
    case DRV_INSTALL:
    case DRV_REMOVE:
        return( DRVCNF_OK );
    }
    return( DefDriverProc( id, hdrv, msg, p1, p2 ) );
}

int FAR PASCAL LibMain( HINSTANCE inst, WORD ds, WORD heap, LPSTR cmd )
{
    return( 1 );
}

int FAR PASCAL __export WEP( int exit_type )
{
    return( 1 );
}
