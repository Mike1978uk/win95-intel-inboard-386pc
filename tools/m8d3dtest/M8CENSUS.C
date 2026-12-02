/* M8CENSUS: what programs have asked of the Direct3D HAL since Windows started.
 *
 * Copyright (c) 2026 the win95-intel-inboard-386pc project. GPL-3.0-or-later.
 *
 * Counters live in M8DD32.DLL (m8d3d.c, M8D3D_CENSUS), which stays loaded after a program exits,
 * so run this straight after it. They add up until restart: compare two reads for one program.
 * Appends to C:\M8CENSUS.TXT, under the label on the command line.
 *
 * Build: wcl386 -q -bt=nt -l=nt_win -ox -i=<watcom>h -i=<watcom>h\nt "-fe=M8CENSUS.EXE" M8CENSUS.C
 */

#include <windows.h>
#include <stdio.h>
#include <string.h>

#define M8_DLL_BASE 0xB0C00000UL
#define CENSUS_MARK 0x4E43384DUL

/* As m8d3d.c. */
typedef struct {
    DWORD   mark;
    DWORD   state_hits[100];
    DWORD   state_values[100];
    DWORD   state_blocks[8];
    DWORD   calls_exec;
    DWORD   calls_one;
    DWORD   calls_indexed;
    DWORD   calls_prims;
    DWORD   prim_types[8];
    DWORD   other_ops;
    DWORD   tris;
    DWORD   tris_textured;
    DWORD   tris_z;
    DWORD   tris_blend;
    DWORD   tris_alphatest;
    DWORD   tris_colorkey;
    DWORD   tris_fog;
    DWORD   tris_perspective;
    DWORD   tris_clipped;
    DWORD   tri_sizes[10];
    DWORD   batch_sizes[10];
    DWORD   contexts;
    DWORD   contexts_z;
    DWORD   targets_set;
    DWORD   tex_created;
    DWORD   tex_sizes[12];
    DWORD   info_data1[16];
    DWORD   info_hits[16];
} CENSUS;

static const void *find_export( const char *name )
{
    const BYTE  *b = (const BYTE *)M8_DLL_BASE;
    const BYTE  *pe;
    const BYTE  *ex;
    const DWORD *names;
    const WORD  *ords;
    const DWORD *funcs;
    DWORD       i;

    if( IsBadReadPtr( b, 0x400 ) ) {
        return( NULL );
    }
    pe = b + *(const DWORD *)(b + 0x3C);
    ex = b + *(const DWORD *)(pe + 0x78);
    names = (const DWORD *)(b + *(const DWORD *)(ex + 32));
    ords = (const WORD *)(b + *(const DWORD *)(ex + 36));
    funcs = (const DWORD *)(b + *(const DWORD *)(ex + 28));
    for( i = 0; i < *(const DWORD *)(ex + 24); ++i ) {
        if( strcmp( (const char *)(b + names[i]), name ) == 0 ) {
            return( b + funcs[ords[i]] );
        }
    }
    return( NULL );
}

static void buckets( FILE *o, const char *name, const DWORD *v, int n )
{
    int i;

    fprintf( o, "%s", name );
    for( i = 0; i < n; ++i ) {
        if( v[i] != 0 ) {
            fprintf( o, "  %d:%lu", 1 << i, (unsigned long)v[i] );
        }
    }
    fprintf( o, "\n" );
}

int PASCAL WinMain( HINSTANCE inst, HINSTANCE prev, LPSTR cmd, int show )
{
    FILE            *o;
    const CENSUS    *c;
    int             i;

    (void)inst;
    (void)prev;
    (void)show;
    o = fopen( "C:\\M8CENSUS.TXT", "a" );
    if( o == NULL ) {
        return( 1 );
    }
    fprintf( o, "== M8CENSUS %s\n", cmd );
    c = (const CENSUS *)find_export( "m8d3d_census" );
    if( c == NULL || IsBadReadPtr( c, sizeof( *c ) ) || c->mark != CENSUS_MARK ) {
        fprintf( o, "no census in this driver\n\n" );
        fclose( o );
        return( 2 );
    }
    /* Clock ticks since Windows started: time in our calls, and in Flip with its engine part. */
    {
        const DWORD     *st = (const DWORD *)find_export( "m8d3d_stat" );
        LARGE_INTEGER   f;
        const DWORD     *wh = (const DWORD *)find_export( "m8d3d_flip_why" );

        QueryPerformanceFrequency( &f );
        {
            /* The wall time between two readings, for frames a second against the time in our calls. */
            LARGE_INTEGER   now;

            QueryPerformanceCounter( &now );
            fprintf( o, "now %lu %lu\n", (unsigned long)now.HighPart, (unsigned long)now.LowPart );
        }
        if( wh != NULL ) {
            fprintf( o, "flipwhy gdi %lu slow %lu unknown %lu cardunknown %lu boxes %lu colour %lu\n", (unsigned long)wh[0],
                     (unsigned long)wh[1], (unsigned long)wh[2], (unsigned long)wh[3], (unsigned long)wh[4], (unsigned long)wh[5] );
        }
        if( st != NULL ) {
            fprintf( o, "clock %lu ours %lu flip %lu engine %lu flips %lu pagewait %lu\n", (unsigned long)f.LowPart,
                     (unsigned long)st[24], (unsigned long)st[12], (unsigned long)st[14], (unsigned long)st[15],
                     (unsigned long)st[19] );
            fprintf( o, "writes %lu pieces %lu\n", (unsigned long)st[25], (unsigned long)st[26] );
            fprintf( o, "flipchain oneshadow %lu shadow %lu  rows copied from the row above %lu  checked %lu differed %lu\n", (unsigned long)st[129],
                     (unsigned long)st[130], (unsigned long)st[128], (unsigned long)st[131], (unsigned long)st[132] );
            fprintf( o, "fifo full reads %lu waits %lu sending %lu forced %lu\n", (unsigned long)st[34], (unsigned long)st[35],
                     (unsigned long)st[44], (unsigned long)st[45] );
            fprintf( o, "phases %lu %lu %lu %lu %lu %lu %lu %lu\n", (unsigned long)st[36], (unsigned long)st[37],
                     (unsigned long)st[38], (unsigned long)st[39], (unsigned long)st[40], (unsigned long)st[41],
                     (unsigned long)st[42], (unsigned long)st[43] );
            fprintf( o, "phasesend %lu %lu %lu %lu %lu %lu %lu %lu\n", (unsigned long)st[46], (unsigned long)st[47],
                     (unsigned long)st[48], (unsigned long)st[49], (unsigned long)st[50], (unsigned long)st[51],
                     (unsigned long)st[52], (unsigned long)st[53] );
            fprintf( o, "feed open %lu frames %lu left %lu ticks %lu fullreads %lu sent %lu cut %lu lockkept %lu ramfront %lu ramunknown %lu ramflush %lu notours %lu partclear %lu overlays %lu sent %lu\n", (unsigned long)st[54],
                     (unsigned long)st[55], (unsigned long)st[56], (unsigned long)st[57], (unsigned long)st[58],
                     (unsigned long)st[59], (unsigned long)st[60], (unsigned long)st[61], (unsigned long)st[62], (unsigned long)st[63], (unsigned long)st[64], (unsigned long)st[65], (unsigned long)st[66], (unsigned long)st[67], (unsigned long)st[68] );
            fprintf( o, "8bpp locks %lu noread %lu wholesurf %lu pxread %lu unlocks %lu pxsent %lu xferticks %lu flips %lu pageflushes %lu\n",
                     (unsigned long)st[72], (unsigned long)st[94], (unsigned long)st[83], (unsigned long)st[73],
                     (unsigned long)st[74], (unsigned long)st[75], (unsigned long)st[76], (unsigned long)st[82],
                     (unsigned long)st[95] );
            fprintf( o, "8bpp flush ticks all %lu pixels %lu maskbuild %lu masksend %lu fills %lu runs pixels %lu masks %lu maskfail %lu\n",
                     (unsigned long)st[96], (unsigned long)st[97], (unsigned long)st[98], (unsigned long)st[99],
                     (unsigned long)st[100], (unsigned long)st[101], (unsigned long)st[102], (unsigned long)st[103] );
            fprintf( o, "8bpp flush ticks epoch %lu rowhash %lu pageins build %lu flush %lu buildpx %lu spans %lu find %lu send %lu\n", (unsigned long)st[104], (unsigned long)st[105],
                     (unsigned long)st[106], (unsigned long)st[107], (unsigned long)st[108],
                     (unsigned long)st[109], (unsigned long)st[110], (unsigned long)st[111] );
            fprintf( o, "callbacks pageins lock %lu unlock %lu blt %lu flip %lu ticks lock %lu unlock %lu blt %lu flip %lu\n",
                     (unsigned long)st[112], (unsigned long)st[113], (unsigned long)st[114], (unsigned long)st[115],
                     (unsigned long)st[116], (unsigned long)st[117], (unsigned long)st[118], (unsigned long)st[119] );
            fprintf( o, "8bpp clears part %lu whole %lu\n", (unsigned long)st[120], (unsigned long)st[121] );
            fprintf( o, "16bpp lockruns frames %lu runs %lu rows %lu rows<=4 %lu ticks %lu\n", (unsigned long)st[122],
                     (unsigned long)st[123], (unsigned long)st[124], (unsigned long)st[125], (unsigned long)st[126] );
            fprintf( o, "sizes %lu %lu %lu %lu joined %lu %lu colours %lu\n", (unsigned long)st[27], (unsigned long)st[28],
                     (unsigned long)st[29], (unsigned long)st[30], (unsigned long)st[31], (unsigned long)st[32], (unsigned long)st[33] );
        }
    }
    fprintf( o, "contexts %lu with Z %lu  targets set %lu  textures %lu\n", (unsigned long)c->contexts,
             (unsigned long)c->contexts_z, (unsigned long)c->targets_set, (unsigned long)c->tex_created );
    fprintf( o, "calls exec %lu one %lu indexed %lu prims %lu  other ops %lu\n", (unsigned long)c->calls_exec,
             (unsigned long)c->calls_one, (unsigned long)c->calls_indexed, (unsigned long)c->calls_prims,
             (unsigned long)c->other_ops );
    fprintf( o, "tris %lu textured %lu z %lu blend %lu alphatest %lu colorkey %lu fog %lu perspective %lu clipped %lu\n",
             (unsigned long)c->tris, (unsigned long)c->tris_textured, (unsigned long)c->tris_z,
             (unsigned long)c->tris_blend, (unsigned long)c->tris_alphatest, (unsigned long)c->tris_colorkey,
             (unsigned long)c->tris_fog, (unsigned long)c->tris_perspective, (unsigned long)c->tris_clipped );
    fprintf( o, "primitive types (1 point, 2 line, 3 strip, 4 list, 5 tri strip, 6 fan):" );
    for( i = 0; i < 8; ++i ) {
        if( c->prim_types[i] != 0 ) {
            fprintf( o, "  %d:%lu", i, (unsigned long)c->prim_types[i] );
        }
    }
    fprintf( o, "\n" );
    buckets( o, "triangle size, longer side from", c->tri_sizes, 10 );
    buckets( o, "triangles a call from", c->batch_sizes, 10 );
    buckets( o, "state pairs a block from", c->state_blocks, 8 );
    buckets( o, "texture longer side from", c->tex_sizes, 12 );
    fprintf( o, "states set (type:times/values seen):" );
    for( i = 0; i < 100; ++i ) {
        if( c->state_hits[i] != 0 ) {
            fprintf( o, "  %d:%lu/%lx", i, (unsigned long)c->state_hits[i], (unsigned long)c->state_values[i] );
        }
    }
    fprintf( o, "\nGetDriverInfo asked:" );
    for( i = 0; i < 16; ++i ) {
        if( c->info_data1[i] != 0 ) {
            fprintf( o, "  %08lx:%lu", (unsigned long)c->info_data1[i], (unsigned long)c->info_hits[i] );
        }
    }
    fprintf( o, "\n\n" );
    fclose( o );
    return( 0 );
}
