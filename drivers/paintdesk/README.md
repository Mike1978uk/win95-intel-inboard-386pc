# Painted Desktop, source

What it does and how to use it: [`dist/paintdesk/`](../../dist/paintdesk/README.md).

| File | |
|---|---|
| `paint.c` | draws the picture into a bitmap in memory: patterns, lattice, Penrose tiles, fractal, text, 16-colour dots |
| `paintdsk.c`, `paintdsk.rc` | the window, the saved choices, handing the picture to Windows |
| `test/host.c` | draws every pattern on the build PC and checks that a repeated strip equals the whole screen |
| `test/pdtime.c` | times the desktop's repaint, whatever paints it |
| `test/pdpal.c` | a program that takes all 256 colours for a while |

`build.ps1 -Test` builds and runs the PC check (MSYS2 mingw32 gcc).

Until 12-29 a DLL inside Explorer drew the desktop live at every repaint. It saved the bitmap's memory, but a full repaint took about
3.8 s in the emulator against 0.4 s for a bitmap ([times](../../docs/captures/2026-12-28_paintdesk/times_old_and_new_route.txt)). It is in the
history before this commit.
