/* Between docksnd.c and mixer.c. Needs the Windows 95 DDK's 16-bit headers: Open Watcom's mmsystem.h is
 * the Windows 3.1 one, without mixers. */
#ifndef MIXER_H
#define MIXER_H

#include <windows.h>
#include <mmsystem.h>
#include <mmddk.h>

#define OUR_MID     1
#define OUR_PID     1
#define OUR_VERSION 0x0100

void  set_level( WORD left, WORD right );       /* 0-FFFFh, to the BlueSCSI */
BOOL  sound_there( void );                      /* DOCKSND.VXD is loaded */

void  mixer_apply( void );
void  mixer_load( void );
void  mixer_save( void );
DWORD mixer_wave_get( void );
void  mixer_wave_set( DWORD v );

#endif
