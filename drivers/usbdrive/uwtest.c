/* UWTEST: random file work on a drive, checked against a copy in memory. All of it happens in a folder of its own,
 * which is removed at the end. No C runtime: Windows 95 has no MSVCRT.DLL.
 *
 *   UWTEST N: seed steps       ends with "ok", or with the first thing that differs
 *   UWTEST N: names 0          renames that change capitals only
 *   UWTEST N: speed C:\file    copies the file there and back, compares it, and tells the times
 */

#include <windows.h>
#include <stdarg.h>

#define FILES 10
#define MOST  0x18000

struct model { BOOL there; BYTE *data; DWORD size, attr; FILETIME time; BOOL time_set; char name[100]; int dir; };
static struct model m[FILES];
static BOOL  dirs[3];
static BYTE *buf;
static char  root[20], last[400];
static DWORD seed;

static void say( const char *fmt, ... )
{
    char    line[1024];
    DWORD   n;
    va_list ap;

    va_start( ap, fmt );
    n = (DWORD)wvsprintfA( line, fmt, ap );
    va_end( ap );
    WriteFile( GetStdHandle( STD_OUTPUT_HANDLE ), line, n, &n, NULL );
}

static DWORD rnd( DWORD below )
{
    seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
    return( (seed >> 4) % below );
}

static void bad( const char *what, DWORD a, DWORD b )
{
    say( "FAILED: %s (%lu, %lu, error %lu) after %s\r\n", what, a, b, GetLastError(), last );
    ExitProcess( 1 );
}

static void path_of( char *to, const char *name, int dir )
{
    if( dir ) wsprintfA( to, "%s\\Sub folder %d\\%s", root, dir, name );
    else wsprintfA( to, "%s\\%s", root, name );
}

static void new_name( char *to )
{
    static const char *const kinds[] = { "FILE%d.TXT", "Long name number %d.document", "Mixed%d.Dat", "a;b+c%d.x.y", "noext%d" };
    wsprintfA( to, kinds[rnd( 5 )], (int)rnd( 30 ) );
}

static BOOL same_name( const char *a, const char *b ) { return( !lstrcmpiA( a, b ) ); }

static int find( const char *name, int dir )
{
    int i;
    for( i = 0; i < FILES; i++ ) if( m[i].there && m[i].dir == dir && same_name( m[i].name, name ) ) return( i );
    return( -1 );
}

static void check( int i )
{
    char   p[260];
    HANDLE h;
    DWORD  at = 0, n, got, k;
    FILETIME t;

    path_of( p, m[i].name, m[i].dir );
    if( (GetFileAttributesA( p ) & 7) != (m[i].attr & 7) ) bad( p, GetFileAttributesA( p ), m[i].attr );
    h = CreateFileA( p, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL );
    if( h == INVALID_HANDLE_VALUE ) bad( p, 0, 0 );
    if( GetFileSize( h, NULL ) != m[i].size ) bad( "size", GetFileSize( h, NULL ), m[i].size );
    if( m[i].time_set && GetFileTime( h, NULL, NULL, &t ) && CompareFileTime( &t, &m[i].time ) ) bad( "time", t.dwLowDateTime, m[i].time.dwLowDateTime );
    while( at < m[i].size ) {
        n = 1 + rnd( 0xA000 );
        if( !ReadFile( h, buf, n, &got, NULL ) || !got ) bad( "read", at, n );
        for( k = 0; k < got; k++ ) if( buf[k] != m[i].data[at + k] ) bad( "data differs at, of", at + k, m[i].size );
        at += got;
    }
    if( !ReadFile( h, buf, 1, &got, NULL ) || got ) bad( "read past the end", got, 0 );
    CloseHandle( h );
}

static void list( int dir )
{
    char p[260], capitals[260];
    WIN32_FIND_DATAA d;
    HANDLE h;
    int    n = 0, want = 0, i;

    path_of( p, "*", dir );
    h = FindFirstFileA( p, &d );
    if( h != INVALID_HANDLE_VALUE ) {
        do {
            if( d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY ) continue;
            i = find( d.cFileName, dir );
            if( i < 0 ) bad( d.cFileName, dir, 0 );
            /* Windows 95 loses a rename to capitals only, now and then, on its own disks too: see names() */
            lstrcpyA( capitals, m[i].name );
            CharUpperA( capitals );
            if( lstrcmpA( d.cFileName, m[i].name ) && lstrcmpA( capitals, m[i].name ) ) { say( "%s listed as %s\r\n", m[i].name, d.cFileName ); bad( "capitals", 0, 0 ); }
            if( d.nFileSizeLow != m[i].size ) bad( "listed size", d.nFileSizeLow, m[i].size );
            n++;
        } while( FindNextFileA( h, &d ) );
        FindClose( h );
    }
    for( i = 0; i < FILES; i++ ) if( m[i].there && m[i].dir == dir ) want++;
    if( n != want ) bad( "names listed", n, want );
}

static void put( HANDLE h, struct model *f, DWORD at, DWORD n )
{
    DWORD k, did;

    if( at + n > MOST ) return;
    for( k = 0; k < n; k++ ) buf[k] = (BYTE)rnd( 256 );
    if( SetFilePointer( h, (LONG)at, NULL, FILE_BEGIN ) != at ) bad( "seek", at, 0 );
    if( !WriteFile( h, buf, n, &did, NULL ) || did != n ) bad( "write", did, n );
    for( k = f->size; k < at; k++ ) f->data[k] = 0;
    for( k = 0; k < n; k++ ) f->data[at + k] = buf[k];
    if( at + n > f->size ) f->size = at + n;
}

static void write_some( int i, DWORD how )
{
    char   p[260];
    HANDLE h;
    DWORD  n = 1 + rnd( 6 ), k, to;
    struct model *f = &m[i];
    FILETIME t;

    path_of( p, f->name, f->dir );
    h = CreateFileA( p, GENERIC_READ | GENERIC_WRITE, 0, NULL, how, FILE_ATTRIBUTE_NORMAL, NULL );
    if( h == INVALID_HANDLE_VALUE ) bad( p, how, 0 );
    if( how != OPEN_EXISTING ) f->size = 0;
    while( n-- ) {
        switch( rnd( 5 ) ) {
        case 0:
            to = rnd( 4 ) ? rnd( f->size + 1 ) : rnd( MOST );
            SetFilePointer( h, (LONG)to, NULL, FILE_BEGIN );
            if( !SetEndOfFile( h ) ) bad( "set size", to, f->size );
            for( k = f->size; k < to; k++ ) f->data[k] = 0;
            f->size = to;
            break;
        case 1: put( h, f, f->size, 1 + rnd( 700 ) ); break;
        case 2: put( h, f, rnd( MOST ), 1 + rnd( 3000 ) ); break;
        default: put( h, f, rnd( f->size + 1 ), 1 + rnd( 0xA000 ) ); break;
        }
        if( rnd( 3 ) == 0 && f->size ) {
            DWORD at = rnd( f->size ), got, want = 1 + rnd( 5000 );
            if( want > f->size - at ) want = f->size - at;
            SetFilePointer( h, (LONG)at, NULL, FILE_BEGIN );
            if( !ReadFile( h, buf, want, &got, NULL ) || got != want ) bad( "read back", got, want );
            for( k = 0; k < got; k++ ) if( buf[k] != f->data[at + k] ) bad( "read back differs", at + k, f->size );
        }
        if( rnd( 8 ) == 0 && !FlushFileBuffers( h ) ) bad( "flush", 0, 0 );
    }
    f->time_set = rnd( 2 );
    if( f->time_set ) {
        DosDateTimeToFileTime( (WORD)(45 << 9 | (1 + rnd( 12 )) << 5 | (1 + rnd( 28 ))), (WORD)(rnd( 24 ) << 11 | rnd( 60 ) << 5 | rnd( 30 )), &t );
        LocalFileTimeToFileTime( &t, &f->time );
        if( !SetFileTime( h, NULL, NULL, &f->time ) ) bad( "set time", 0, 0 );
    }
    if( !CloseHandle( h ) ) bad( "close", 0, 0 );
}

static void step( void )
{
    char p[260], q[260], name[100];
    int  i = (int)rnd( FILES ), dir = (int)rnd( 3 );
    DWORD k, a;

    if( dir && !dirs[dir] ) {
        wsprintfA( p, "%s\\Sub folder %d", root, dir );
        wsprintfA( last, "mkdir %s", p );
        if( !CreateDirectoryA( p, NULL ) ) bad( "mkdir", 0, 0 );
        if( CreateDirectoryA( p, NULL ) ) bad( "mkdir twice", 0, 0 );
        dirs[dir] = TRUE;
    }
    new_name( name );
    if( !m[i].there ) {
        if( find( name, dir ) >= 0 ) return;
        path_of( p, name, dir );
        for( k = 0; k < FILES; k++ ) if( m[k].there && rnd( 3 ) == 0 ) break;
        m[i].dir = dir;
        lstrcpyA( m[i].name, name );
        if( k < FILES ) {
            path_of( q, m[k].name, m[k].dir );
            wsprintfA( last, "copy %s to %s", q, p );
            if( !CopyFileA( q, p, TRUE ) ) bad( "copy", 0, 0 );
            if( CopyFileA( q, p, TRUE ) ) bad( "copy over", 0, 0 );
            m[i].size = m[k].size;
            for( a = 0; a < m[k].size; a++ ) m[i].data[a] = m[k].data[a];
            m[i].time = m[k].time;
            m[i].time_set = m[k].time_set;
            m[i].attr = m[k].attr;
        } else {
            wsprintfA( last, "create %s", p );
            m[i].attr = 0;
            write_some( i, CREATE_NEW );
        }
        m[i].there = TRUE;
        check( i );
        return;
    }
    path_of( p, m[i].name, m[i].dir );
    switch( rnd( 8 ) ) {
    case 0: case 1:
        wsprintfA( last, "write %s", p );
        if( m[i].attr & 1 ) {
            HANDLE h = CreateFileA( p, GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL );
            if( h != INVALID_HANDLE_VALUE ) bad( "a read-only file opened", 0, 0 );
            return;
        }
        write_some( i, rnd( 4 ) ? OPEN_EXISTING : CREATE_ALWAYS );
        break;
    case 2:
        wsprintfA( last, "delete %s", p );
        if( m[i].attr & 1 ) { if( DeleteFileA( p ) ) bad( "a read-only file went", 0, 0 ); return; }
        if( !DeleteFileA( p ) ) bad( "delete", 0, 0 );
        if( GetFileAttributesA( p ) != 0xFFFFFFFF ) bad( "still there", 0, 0 );
        m[i].there = FALSE;
        return;
    case 3: case 4:
        if( rnd( 4 ) == 0 ) { lstrcpyA( name, m[i].name ); if( rnd( 2 ) ) CharUpperA( name ); else CharLowerA( name ); dir = m[i].dir; }
        path_of( q, name, dir );
        wsprintfA( last, "rename %s to %s", p, q );
        if( find( name, dir ) >= 0 && find( name, dir ) != i ) { if( MoveFileA( p, q ) ) bad( "renamed onto another", 0, 0 ); return; }
        if( !MoveFileA( p, q ) ) bad( "rename", 0, 0 );
        lstrcpyA( m[i].name, name );
        m[i].dir = dir;
        break;
    case 5:
        a = rnd( 8 );
        wsprintfA( last, "attributes %lu %s", a, p );
        if( !SetFileAttributesA( p, a ? a : FILE_ATTRIBUTE_NORMAL ) ) bad( "attributes", a, 0 );
        m[i].attr = a;
        break;
    default:
        list( dir );
        break;
    }
    check( i );
}

/* The folder must hold one file, spelled exactly so. */
static void spelled( const char *folder, const char *name )
{
    char p[260];
    WIN32_FIND_DATAA d;
    HANDLE h;

    wsprintfA( p, "%s\\*", folder );
    h = FindFirstFileA( p, &d );
    while( h != INVALID_HANDLE_VALUE && d.cFileName[0] == '.' ) if( !FindNextFileA( h, &d ) ) d.cFileName[0] = '?';
    if( h != INVALID_HANDLE_VALUE ) FindClose( h );
    say( "%s %s: listed as %s\r\n", lstrcmpA( d.cFileName, name ) ? "WRONG" : "ok   ", last, d.cFileName );
}

static void names( void )
{
    static const char *const pair[][2] = {
        { "abc1", "ABC1" }, { "ABC2", "abc2" }, { "abc3", "Abc3" }, { "Abc4", "ABC4" }, { "abc5.txt", "ABC5.TXT" },
        { "ABC6.TXT", "abc6.txt" }, { "Long name one.document", "LONG NAME ONE.DOCUMENT" }, { "a;b.x.y", "A;B.X.Y" }, { "abc7", "XYZ7" }, { "ABC8", "xyz8" } };
    DWORD i, set;
    char p[260], q[260];

    for( i = 0; i < 2 * (sizeof( pair ) / sizeof( pair[0] )); i++ ) {
        const char *a = pair[i / 2][0], *b = pair[i / 2][1];
        HANDLE h;
        wsprintfA( p, "%s\\%s", root, a );
        wsprintfA( q, "%s\\%s", root, b );
        set = i & 1;                    /* the second time the attributes are set by the new spelling first */
        h = CreateFileA( p, GENERIC_WRITE, 0, NULL, CREATE_NEW, 0, NULL );
        if( h == INVALID_HANDLE_VALUE ) bad( p, 0, 0 );
        CloseHandle( h );
        if( set ) SetFileAttributesA( q, FILE_ATTRIBUTE_ARCHIVE );
        if( !MoveFileA( p, q ) ) bad( q, 0, 0 );
        wsprintfA( last, "%s to %s%s", a, b, set ? ", opened by both" : "" );
        spelled( root, b );
        DeleteFileA( q );
    }
    RemoveDirectoryA( root );
    ExitProcess( 0 );
}

static DWORD copy_timed( const char *from, const char *to )
{
    DWORD t = GetTickCount();
    if( !CopyFileA( from, to, FALSE ) ) bad( to, 0, 0 );
    t = GetTickCount() - t;
    return( t ? t : 1 );
}

static void compare( const char *a, const char *b )
{
    HANDLE f = CreateFileA( a, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL );
    HANDLE g = CreateFileA( b, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL );
    DWORD  n, k, i, at = 0;

    if( f == INVALID_HANDLE_VALUE || g == INVALID_HANDLE_VALUE ) bad( "open to compare", 0, 0 );
    do {
        if( !ReadFile( f, buf, 0x4000, &n, NULL ) || !ReadFile( g, buf + 0x4000, 0x4000, &k, NULL ) || n != k ) bad( "compare", at + n, at + k );
        for( i = 0; i < n; i++ ) if( buf[i] != buf[0x4000 + i] ) bad( "copies differ", at + i, 0 );
        at += n;
    } while( n );
    CloseHandle( f );
    CloseHandle( g );
}

void entry( void )
{
    char  line[260], *argv[4] = { 0 }, *p = line, t[60], u[60];
    DWORD steps, i, n, size, a, b, told = 0;
    const char *mode;

    lstrcpynA( line, GetCommandLineA(), sizeof line );
    for( n = 0; *p && n < 4; ) {
        while( *p == ' ' ) ++p;
        if( !*p ) break;
        argv[n++] = p;
        while( *p && *p != ' ' ) ++p;
        if( *p ) *p++ = 0;
    }
    if( n < 4 ) { say( "UWTEST N: seed steps | UWTEST N: speed C:\\file\r\n" ); ExitProcess( 2 ); }
    buf = VirtualAlloc( NULL, 0x10000, MEM_COMMIT, PAGE_READWRITE );
    if( !lstrcmpiA( argv[2], "speed" ) ) {
        HANDLE h = CreateFileA( argv[3], GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL );
        size = GetFileSize( h, NULL );
        CloseHandle( h );
        wsprintfA( t, "%c:\\UWSPEED.TMP", argv[1][0] );
        wsprintfA( u, "C:\\WINDOWS\\TEMP\\UWSPEED.TMP" );
        a = copy_timed( argv[3], t );
        b = copy_timed( t, u );
        compare( argv[3], t );
        compare( argv[3], u );
        DeleteFileA( t );
        DeleteFileA( u );
        say( "%lu bytes: written in %lu ms, %lu KB/s; read in %lu ms, %lu KB/s; the copies are the same\r\n", size, a, size / a * 1000 / 1024, b, size / b * 1000 / 1024 );
        ExitProcess( 0 );
    }
    mode = argv[2];
    for( seed = steps = 0; *argv[2]; argv[2]++ ) seed = seed * 10 + (DWORD)(*argv[2] - '0');
    seed = seed * 2654435761u | 1;
    for( ; *argv[3]; argv[3]++ ) steps = steps * 10 + (DWORD)(*argv[3] - '0');
    for( i = 0; i < FILES; i++ ) m[i].data = VirtualAlloc( NULL, MOST, MEM_COMMIT, PAGE_READWRITE );
    if( !buf || !m[FILES - 1].data ) bad( "memory", 0, 0 );
    wsprintfA( root, "%c:\\UWTEST.TMP", argv[1][0] );
    lstrcpyA( last, "the start" );
    if( !CreateDirectoryA( root, NULL ) ) bad( root, 0, 0 );
    if( !lstrcmpiA( mode, "names" ) ) names();
    n = GetTickCount();
    for( i = 0; i < steps; i++ ) {
        step();
        if( GetTickCount() - n > 1000 * (told + 1) ) { told = (GetTickCount() - n) / 1000; say( "%lu s: step %lu, %s\r\n", told, i, last ); }
    }
    lstrcpyA( last, "the last step" );
    for( i = 0; i < 3; i++ ) if( !i || dirs[i] ) list( (int)i );
    for( i = 0; i < FILES; i++ ) if( m[i].there ) check( (int)i );
    if( RemoveDirectoryA( root ) ) bad( "a folder that is not empty went", 0, 0 );
    for( i = 0; i < FILES; i++ ) if( m[i].there ) {
        path_of( line, m[i].name, m[i].dir );
        SetFileAttributesA( line, FILE_ATTRIBUTE_NORMAL );
        if( !DeleteFileA( line ) ) bad( line, 0, 0 );
    }
    for( i = 1; i < 3; i++ ) { wsprintfA( line, "%s\\Sub folder %lu", root, i ); if( dirs[i] && !RemoveDirectoryA( line ) ) bad( line, 0, 0 ); }
    if( !RemoveDirectoryA( root ) ) bad( root, 0, 0 );
    say( "ok: %lu steps, %lu ms\r\n", steps, GetTickCount() - n );
    ExitProcess( 0 );
}
