# MicroWeb+ - a DOS web browser for the 5160, through the BlueSCSI proxy

MicroWeb+ is our fork of [MicroWeb](https://github.com/jhhoward/MicroWeb) by James Howard (GPL-2.0),
a graphical web browser for 8088 PCs. The BlueSCSI's proxy (firmware 0076-0077) fetches pages, does the
TLS, and passes them on over the DaynaPORT, so the 5160 runs no TLS and needs only mTCP's packet driver
stack, which MicroWeb already has.

## On the 5160

Boot menu entry **MWEB** (DOS only, no agent, so the keyboard and mouse are the user's). It loads
`INBRDPC.SYS`, the CPU and refresh set-up, the T130B ASPI driver, the DaynaPORT packet driver and
CuteMouse, runs mTCP's DHCP once, then stops at `C:\MWEB`. `EXIT` restarts into the default menu
entry (Windows). No batch file: MicroWeb+ is `C:\MWEB\MWEB.EXE`.

```
MWEB [url]          the mode used last (first time: 800x600 on a VGA; 640x480 if the card refuses it)
MWEB -safe [url]    640x480, 16 colours, and keep it: the way back from a mode the screen cannot show
MWEB -pick [url]    MicroWeb's mode menu; the choice is kept
MWEB -help          the options
MICROWEB [url]      MicroWeb 2.1 as released, the fallback
```

In the browser, **F9** opens the display mode page. A mode with the same fonts and colour depth as
the current one (t, u and i on this card) switches in place and the page comes back at the new size;
any other is saved and used from the next start. `stage/README.TXT` is the on-card quick reference.

Settings, `MWEB.CFG` beside the program (`stage/MWEB.CFG` is the card's):

```
video=t                    mode letter, as in the start-up menu
proxy=172.31.86.1:8080     the BlueSCSI proxy; HTTP_PROXY in the environment overrides it
```

mTCP's settings come from `MTCP.CFG` beside the program unless `MTCPCFG` is set.

## What the fork changes (`patches/`)

- **800x600 in 16 colours**, two ways: the ATI card's own mode 6Ah, and VESA mode 102h for other SVGA
  cards. Planar 800x600 is 60,000 bytes a plane, inside one 64 KB window, so it uses MicroWeb's existing
  16-colour renderer with no bank switching: a full redraw writes ~1.6x the bytes of 640x480. The
  256-colour VESA modes would write 8-12x and need ATI's `VVESA.COM` resident.
- **A mouse pointer drawn by MicroWeb** in the 16-colour renderer: mouse drivers draw none in
  non-standard modes such as 6Ah (CuteMouse: "all standard graphics and text modes" only).
- **Display mode page (F9)** with an in-place switch between modes that share fonts and colour depth.
- **Settings in `MWEB.CFG`** (`video=`, `proxy=`), and the options `-safe`, `-pick`, `-help`; the
  first run picks 800x600 on a VGA.
- **A refused mode falls back** to 640x480 16 colours instead of stopping with an error. A mode the
  card accepts but the monitor cannot show cannot be detected; `MWEB -safe` is the way back.

Tested 2026-12-21 on the 5160 (ATI Graphics Ultra, serial mouse on COM1): pages load and the pointer
works at 800x600. MicroWeb itself was not changed for HTTP: it waited for a length the proxy did not
send, which firmware 0077 fixes on the proxy side (chunked replies to HTTP/1.1 clients).

## Building

Open Watcom v2 at `C:\WATCOM` (`docs/host_tools.md`). Source at `C:\mw\src`, branch `microweb-plus`,
from jhhoward/MicroWeb `fdab490`; apply `patches/` with `git am`. Then in `project\DOS`:

```
set PATH=C:\WATCOM\binnt64;C:\WATCOM\binnt;%PATH%
set INCLUDE=C:\WATCOM\h
set WATCOM=C:\WATCOM
wmake
```

## Credits

- MicroWeb - James Howard, https://github.com/jhhoward/MicroWeb (GPL-2.0). The browser, renderer,
  mTCP integration; this fork adds only what is listed above. To be offered back upstream.
- mTCP (`DHCP.EXE`, the TCP library inside MicroWeb) - Michael Brutman, https://www.brutman.com/mTCP/ (GPL-3.0).
- CuteMouse 2.1b4 (`CTMOUSE.EXE`) - the FreeDOS project, https://www.ibiblio.org/pub/micro/pc-stuff/freedos/files/repositories/1.3/base/ctmouse.zip (GPL-2.0).
- The 800x600 16-colour mode number and the VVESA requirement for 256 colours come from ATI's
  `README.ATI` and `VVESA.TXT` (`docs/ati_readme_findings_2026_10_23.md`).
