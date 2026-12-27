/* The mixer half of DOCKSND.DRV: Windows' Volume Control and speaker icon for the dock and the headset.
 *
 * One destination ("Volume") with one source ("Wave"), each with a fader and a mute. The BlueSCSI does
 * the scaling, so this only works out one left and one right level and hands them to set_level(). */

#include "mixer.h"
#include <string.h>

#define LINE_DST     0xFFFF0000L         /* destination 0, no source */
#define LINE_SRC     0x00000000L         /* destination 0, source 0 */
#define CONTROLS     4                   /* 0 volume, 1 its mute, 2 wave, 3 its mute */
#define IS_MUTE( c ) ((c) & 1)
#define CLIENTS      16

static const char our_name[] = "BlueSCSI dock sound";
static const char ini[] = "SYSTEM.INI", section[] = "docksnd.drv";

static WORD level[2][2] = { { 0xFFFF, 0xFFFF }, { 0xFFFF, 0xFFFF } };   /* [volume, wave][left, right] */
static WORD muted[2];
static BOOL unsaved;

static struct {
    BOOL  used;
    HMIXER hmx;
    DWORD cb, inst;
    UINT  flags;
} client[CLIENTS];

static WORD scale( WORD a, WORD b )
{
    return( (WORD)(((DWORD)a * b + 0x8000L) >> 16) );
}

void mixer_apply( void )
{
    BOOL off = muted[0] || muted[1];
    set_level( off ? 0 : scale( level[0][0], level[1][0] ), off ? 0 : scale( level[0][1], level[1][1] ) );
}

static void changed( WORD c )
{
    int i;
    unsaved = TRUE;
    mixer_apply();
    for( i = 0; i < CLIENTS; i++ )
        if( client[i].used && client[i].flags )
            DriverCallback( client[i].cb, client[i].flags, (HANDLE)client[i].hmx, MM_MIXM_CONTROL_CHANGE,
                            client[i].inst, (DWORD)c, 0 );
}

/* waveOutSetVolume and the Wave fader are the same thing: left in the low word */
DWORD mixer_wave_get( void )
{
    return( MAKELONG( level[1][0], level[1][1] ) );
}

void mixer_wave_set( DWORD v )
{
    if( v == mixer_wave_get() ) { mixer_apply(); return; }
    level[1][0] = LOWORD( v );
    level[1][1] = HIWORD( v );
    changed( 2 );
}

void mixer_load( void )
{
    level[0][0] = GetPrivateProfileInt( section, "Left", 0xFFFF, ini );
    level[0][1] = GetPrivateProfileInt( section, "Right", 0xFFFF, ini );
    muted[0] = GetPrivateProfileInt( section, "Mute", 0, ini ) != 0;
}

/* Only the main volume: a program that turned its own Wave level down must not leave it down for good */
void mixer_save( void )
{
    char s[8];
    if( !unsaved ) return;
    unsaved = FALSE;
    wsprintf( s, "%u", level[0][0] );
    WritePrivateProfileString( section, "Left", s, ini );
    wsprintf( s, "%u", level[0][1] );
    WritePrivateProfileString( section, "Right", s, ini );
    WritePrivateProfileString( section, "Mute", muted[0] ? "1" : "0", ini );
}

static void line_info( MIXERLINE FAR *l, BOOL src )
{
    MIXERLINE m;
    WORD n = l->cbStruct < sizeof( m ) ? (WORD)l->cbStruct : sizeof( m );

    _fmemset( &m, 0, sizeof( m ) );
    m.cbStruct = n;
    m.dwLineID = src ? LINE_SRC : LINE_DST;
    m.dwSource = src ? 0 : 0xFFFFFFFFL;
    m.fdwLine = MIXERLINE_LINEF_ACTIVE | (src ? MIXERLINE_LINEF_SOURCE : 0);
    m.dwComponentType = src ? MIXERLINE_COMPONENTTYPE_SRC_WAVEOUT : MIXERLINE_COMPONENTTYPE_DST_SPEAKERS;
    m.cChannels = 2;
    m.cConnections = src ? 0 : 1;
    m.cControls = 2;
    lstrcpy( m.szShortName, src ? "Wave" : "Volume" );
    lstrcpy( m.szName, src ? "Wave" : "Volume Control" );
    if( src ) {
        m.Target.dwType = MIXERLINE_TARGETTYPE_WAVEOUT;
        m.Target.wMid = OUR_MID;
        m.Target.wPid = OUR_PID;
        m.Target.vDriverVersion = OUR_VERSION;
        lstrcpy( m.Target.szPname, our_name );
    }
    _fmemcpy( l, &m, n );
}

static DWORD get_line( MIXERLINE FAR *l, DWORD how )
{
    if( l->cbStruct < 40 ) return( MMSYSERR_INVALPARAM );
    switch( how & MIXER_GETLINEINFOF_QUERYMASK ) {
    case MIXER_GETLINEINFOF_DESTINATION:
        if( l->dwDestination ) return( MIXERR_INVALLINE );
        line_info( l, FALSE );
        return( MMSYSERR_NOERROR );
    case MIXER_GETLINEINFOF_SOURCE:
        if( l->dwDestination || l->dwSource ) return( MIXERR_INVALLINE );
        line_info( l, TRUE );
        return( MMSYSERR_NOERROR );
    case MIXER_GETLINEINFOF_LINEID:
        if( l->dwLineID != LINE_DST && l->dwLineID != LINE_SRC ) return( MIXERR_INVALLINE );
        line_info( l, l->dwLineID == LINE_SRC );
        return( MMSYSERR_NOERROR );
    case MIXER_GETLINEINFOF_COMPONENTTYPE:
        if( l->dwComponentType == MIXERLINE_COMPONENTTYPE_DST_SPEAKERS ) line_info( l, FALSE );
        else if( l->dwComponentType == MIXERLINE_COMPONENTTYPE_SRC_WAVEOUT ) line_info( l, TRUE );
        else return( MIXERR_INVALLINE );
        return( MMSYSERR_NOERROR );
    case MIXER_GETLINEINFOF_TARGETTYPE:
        /* the Sound Blaster's mixer is asked the same question: only our own wave device is ours */
        if( l->cbStruct < sizeof( MIXERLINE ) || l->Target.dwType != MIXERLINE_TARGETTYPE_WAVEOUT
            || l->Target.wMid != OUR_MID || l->Target.wPid != OUR_PID
            || lstrcmpi( l->Target.szPname, our_name ) ) return( MIXERR_INVALLINE );
        line_info( l, TRUE );
        return( MMSYSERR_NOERROR );
    }
    return( MMSYSERR_NOTSUPPORTED );
}

static void control_info( MIXERCONTROL FAR *c, DWORD room, WORD id )
{
    MIXERCONTROL m;

    _fmemset( &m, 0, sizeof( m ) );
    m.cbStruct = sizeof( m );
    m.dwControlID = id;
    if( IS_MUTE( id ) ) {
        m.dwControlType = MIXERCONTROL_CONTROLTYPE_MUTE;
        m.fdwControl = MIXERCONTROL_CONTROLF_UNIFORM;
        m.Bounds.dwMaximum = 1;
        lstrcpy( m.szShortName, "Mute" );
    } else {
        m.dwControlType = MIXERCONTROL_CONTROLTYPE_VOLUME;
        m.Bounds.dwMaximum = 0xFFFF;
        m.Metrics.cSteps = 32;
        lstrcpy( m.szShortName, "Volume" );
    }
    lstrcpy( m.szName, m.szShortName );
    _fmemcpy( c, &m, room < sizeof( m ) ? (WORD)room : sizeof( m ) );
}

static DWORD get_controls( MIXERLINECONTROLS FAR *q, DWORD how )
{
    WORD first;

    if( (how & MIXER_GETLINECONTROLSF_QUERYMASK) == MIXER_GETLINECONTROLSF_ONEBYID ) {
        if( q->dwControlID >= CONTROLS ) return( MIXERR_INVALCONTROL );
        control_info( q->pamxctrl, q->cbmxctrl, (WORD)q->dwControlID );
        q->dwLineID = q->dwControlID < 2 ? LINE_DST : LINE_SRC;
        return( MMSYSERR_NOERROR );
    }
    if( q->dwLineID != LINE_DST && q->dwLineID != LINE_SRC ) return( MIXERR_INVALLINE );
    first = q->dwLineID == LINE_DST ? 0 : 2;
    switch( how & MIXER_GETLINECONTROLSF_QUERYMASK ) {
    case MIXER_GETLINECONTROLSF_ALL:
        if( q->cControls != 2 ) return( MMSYSERR_INVALPARAM );
        control_info( q->pamxctrl, q->cbmxctrl, first );
        control_info( (MIXERCONTROL FAR *)((char FAR *)q->pamxctrl + (WORD)q->cbmxctrl), q->cbmxctrl, first + 1 );
        return( MMSYSERR_NOERROR );
    case MIXER_GETLINECONTROLSF_ONEBYTYPE:
        if( q->dwControlType == MIXERCONTROL_CONTROLTYPE_MUTE ) first++;
        else if( q->dwControlType != MIXERCONTROL_CONTROLTYPE_VOLUME ) return( MIXERR_INVALCONTROL );
        control_info( q->pamxctrl, q->cbmxctrl, first );
        return( MMSYSERR_NOERROR );
    }
    return( MMSYSERR_NOTSUPPORTED );
}

/* Both kinds of value are one DWORD a channel; one channel stands for both sides */
static DWORD details( MIXERCONTROLDETAILS FAR *d, DWORD how, BOOL set )
{
    DWORD FAR *v = (DWORD FAR *)d->paDetails;
    WORD id = (WORD)d->dwControlID, line = id >> 1, l, r;

    if( how & MIXER_GETCONTROLDETAILSF_QUERYMASK ) return( MMSYSERR_NOTSUPPORTED );
    if( d->dwControlID >= CONTROLS ) return( MIXERR_INVALCONTROL );
    if( d->cbDetails != sizeof( DWORD ) || d->cChannels < 1 || d->cChannels > (IS_MUTE( id ) ? 1 : 2) || !v )
        return( MMSYSERR_INVALPARAM );
    if( IS_MUTE( id ) ) {
        if( !set ) v[0] = muted[line];
        else if( (v[0] != 0) != muted[line] ) { muted[line] = v[0] != 0; changed( id ); }
        return( MMSYSERR_NOERROR );
    }
    if( !set ) {
        if( d->cChannels == 2 ) { v[0] = level[line][0]; v[1] = level[line][1]; }
        else v[0] = level[line][0] > level[line][1] ? level[line][0] : level[line][1];
        return( MMSYSERR_NOERROR );
    }
    if( v[0] > 0xFFFFL || (d->cChannels == 2 && v[1] > 0xFFFFL) ) return( MIXERR_INVALVALUE );
    l = (WORD)v[0];
    r = d->cChannels == 2 ? (WORD)v[1] : l;
    if( l != level[line][0] || r != level[line][1] ) {
        level[line][0] = l;
        level[line][1] = r;
        changed( id );
    }
    return( MMSYSERR_NOERROR );
}

DWORD FAR PASCAL __export __loadds mxdMessage( UINT id, UINT msg, DWORD user, DWORD p1, DWORD p2 )
{
    int i;

    switch( msg ) {
    case MXDM_GETNUMDEVS:
        return( sound_there() ? 1 : 0 );
    case MXDM_GETDEVCAPS: {
        MIXERCAPS c;
        _fmemset( &c, 0, sizeof( c ) );
        c.wMid = OUR_MID; c.wPid = OUR_PID; c.vDriverVersion = OUR_VERSION;
        lstrcpy( c.szPname, our_name );
        c.cDestinations = 1;
        _fmemcpy( (void FAR *)p1, &c, (WORD)p2 < sizeof( c ) ? (WORD)p2 : sizeof( c ) );
        return( MMSYSERR_NOERROR );
    }
    case MXDM_OPEN: {
        MIXEROPENDESC FAR *o = (MIXEROPENDESC FAR *)p1;
        for( i = 0; i < CLIENTS && client[i].used; i++ ) ;
        if( i == CLIENTS ) return( MMSYSERR_NOMEM );
        client[i].hmx = o->hmx;
        client[i].cb = o->dwCallback;
        client[i].inst = o->dwInstance;
        client[i].flags = HIWORD( p2 & CALLBACK_TYPEMASK );
        client[i].used = TRUE;
        *(DWORD FAR *)user = i + 1;
        return( MMSYSERR_NOERROR );
    }
    case MXDM_CLOSE:
        if( user && user <= CLIENTS ) client[(WORD)user - 1].used = FALSE;
        mixer_save();
        return( MMSYSERR_NOERROR );
    case MXDM_GETLINEINFO:
        return( get_line( (MIXERLINE FAR *)p1, p2 ) );
    case MXDM_GETLINECONTROLS:
        return( get_controls( (MIXERLINECONTROLS FAR *)p1, p2 ) );
    case MXDM_GETCONTROLDETAILS:
        return( details( (MIXERCONTROLDETAILS FAR *)p1, p2, FALSE ) );
    case MXDM_SETCONTROLDETAILS:
        return( details( (MIXERCONTROLDETAILS FAR *)p1, p2, TRUE ) );
    }
    return( MMSYSERR_NOTSUPPORTED );
}
