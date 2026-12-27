/* MIXTEST: checks the mixer of "BlueSCSI dock sound" through Windows' own mixer calls. No sound is played.
 * MIXTEST show prints it and changes nothing; otherwise the main level and mute are changed and put back. */
#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>
#include <string.h>
#define NAME "BlueSCSI dock sound"
static int bad;
static void ok( int good, const char *what ) { printf( "%s  %s\n", good ? "ok  " : "FAIL", what ); if( !good ) bad++; }
static HMIXER hm;
static MMRESULT ctl( DWORD id, DWORD ch, DWORD *v, int set ) {
    MIXERCONTROLDETAILS d; memset( &d, 0, sizeof d );
    d.cbStruct = sizeof d; d.dwControlID = id; d.cChannels = ch; d.cbDetails = 4; d.paDetails = v;
    return set ? mixerSetControlDetails( (HMIXEROBJ)hm, &d, 0 ) : mixerGetControlDetails( (HMIXEROBJ)hm, &d, 0 );
}
static int find( DWORD line, DWORD type, DWORD *id ) {
    MIXERLINECONTROLSA q; MIXERCONTROLA c; memset( &q, 0, sizeof q ); memset( &c, 0, sizeof c );
    q.cbStruct = sizeof q; q.dwLineID = line; q.dwControlType = type; q.cControls = 1; q.cbmxctrl = sizeof c; q.pamxctrl = &c;
    if( mixerGetLineControlsA( (HMIXEROBJ)hm, &q, MIXER_GETLINECONTROLSF_ONEBYTYPE ) ) return 0;
    *id = c.dwControlID; printf( "      control %lu \"%s\" 0..%lu\n", c.dwControlID, c.szName, c.Bounds.dwMaximum ); return 1;
}
int main( int ac, char **av ) {
    UINT i, n = mixerGetNumDevs(), me = 99, w = 99, id; MIXERCAPSA mc; WAVEOUTCAPSA wc; MIXERLINEA l;
    DWORD dv, dm, sv, sm, old[2], v[2], m, oldm, wold, x; MIXERLINECONTROLSA q; MIXERCONTROLA two[2];
    for( i = 0; i < n; i++ ) { mixerGetDevCapsA( i, &mc, sizeof mc ); printf( "mixer %u: %s\n", i, mc.szPname ); if( !strcmp( mc.szPname, NAME ) ) me = i; }
    for( i = 0; i < waveOutGetNumDevs(); i++ ) { waveOutGetDevCapsA( i, &wc, sizeof wc ); printf( "wave %u: %s\n", i, wc.szPname ); if( !strcmp( wc.szPname, NAME ) ) w = i; }
    ok( me != 99, "Windows lists our mixer" ); if( me == 99 ) return 1;
    ok( w != 99 && !mixerGetID( (HMIXEROBJ)w, &id, MIXER_OBJECTF_WAVEOUT ) && id == me, "our wave device leads to our mixer" );
    ok( !mixerOpen( &hm, me, 0, 0, MIXER_OBJECTF_MIXER ), "opens" );
    memset( &l, 0, sizeof l ); l.cbStruct = sizeof l; l.dwComponentType = MIXERLINE_COMPONENTTYPE_DST_SPEAKERS;
    ok( !mixerGetLineInfoA( (HMIXEROBJ)hm, &l, MIXER_GETLINEINFOF_COMPONENTTYPE ), "has a speakers line" );
    printf( "      \"%s\" sources %lu controls %lu\n", l.szName, l.cConnections, l.cControls );
    memset( &q, 0, sizeof q ); q.cbStruct = sizeof q; q.dwLineID = l.dwLineID; q.cControls = 2; q.cbmxctrl = sizeof two[0]; q.pamxctrl = two;
    ok( !mixerGetLineControlsA( (HMIXEROBJ)hm, &q, MIXER_GETLINECONTROLSF_ALL ), "lists all controls" );
    ok( find( l.dwLineID, MIXERCONTROL_CONTROLTYPE_VOLUME, &dv ) && find( l.dwLineID, MIXERCONTROL_CONTROLTYPE_MUTE, &dm ), "main volume and mute" );
    l.cbStruct = sizeof l; l.dwDestination = 0; l.dwSource = 0;
    ok( !mixerGetLineInfoA( (HMIXEROBJ)hm, &l, MIXER_GETLINEINFOF_SOURCE ), "has a source line" ); printf( "      \"%s\"\n", l.szName );
    ok( find( l.dwLineID, MIXERCONTROL_CONTROLTYPE_VOLUME, &sv ) && find( l.dwLineID, MIXERCONTROL_CONTROLTYPE_MUTE, &sm ), "wave volume and mute" );
    ok( !ctl( dv, 2, old, 0 ) && !ctl( dm, 1, &oldm, 0 ), "reads the main level" ); printf( "      main %lu %lu mute %lu\n", old[0], old[1], oldm );
    if( ac > 1 && !strcmp( av[1], "show" ) ) return bad;
    v[0] = 0x4000; v[1] = 0x8000; ok( !ctl( dv, 2, v, 1 ), "sets the main level" );
    v[0] = v[1] = 0; ctl( dv, 2, v, 0 ); ok( v[0] == 0x4000 && v[1] == 0x8000, "reads the same back, left and right" );
    v[0] = 0x2000; ctl( dv, 1, v, 1 ); v[0] = v[1] = 0; ctl( dv, 2, v, 0 ); ok( v[0] == 0x2000 && v[1] == 0x2000, "one value sets both sides" );
    m = 1; ok( !ctl( dm, 1, &m, 1 ) && !ctl( dm, 1, &m, 0 ) && m == 1, "mutes" );
    waveOutGetVolume( (HWAVEOUT)w, &wold ); waveOutSetVolume( (HWAVEOUT)w, 0x60003000 );
    v[0] = v[1] = 0; ctl( sv, 2, v, 0 ); ok( v[0] == 0x3000 && v[1] == 0x6000, "a program's own volume shows on the Wave slider" );
    v[0] = 0x1000; v[1] = 0x7000; ctl( sv, 2, v, 1 ); x = 0; waveOutGetVolume( (HWAVEOUT)w, &x ); ok( x == 0x70001000, "and the slider shows in the program" );
    ok( ctl( 9, 1, &m, 0 ) != 0, "refuses a control it does not have" );
    waveOutSetVolume( (HWAVEOUT)w, wold ); ctl( dv, 2, old, 1 ); ctl( dm, 1, &oldm, 1 );
    v[0] = v[1] = 1; ctl( dv, 2, v, 0 ); ok( v[0] == old[0] && v[1] == old[1], "put back as it was" );
    mixerClose( hm ); printf( bad ? "%d FAILED\n" : "PASS\n", bad ); return bad;
}
