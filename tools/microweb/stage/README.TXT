MicroWeb+ on the 5160 - quick reference
=======================================

Boot menu: pick MWEB (DOS only, no agent: keyboard and mouse are yours).
The network is set up at boot. EXIT at the C:\MWEB prompt restarts into Windows.

  MWEB [url]          browse, in the mode used last (first time: 800x600)
  MWEB -safe [url]    640x480 16 colours, and keep it - if the screen stays
                      blank after a mode change, press Esc and type this
  MWEB -pick [url]    choose the mode from a menu, and keep it
  MWEB -help          the options
  MICROWEB [url]      MicroWeb 2.1 as released (fallback; asks for a mode)

In the browser:
  F9          display mode: click a mode, the page comes back in it
  F6, Ctrl+L  address bar        F5  reload        Backspace  back
  F3          hide/show bars     F2  invert colours          Esc  quit

Modes on this card (ATI Graphics Ultra):
  t  800x600 16 colours (ATI mode 6Ah)   - default, same size as Windows
  u  800x600 16 colours (VESA 102h)      - the same, for other SVGA cards
  i  640x480 16 colours (VGA)            - safe on any VGA
A mode the card refuses starts in 640x480 by itself.

Settings: C:\MWEB\MWEB.CFG
  video=t                  mode letter
  proxy=172.31.86.1:8080   the BlueSCSI proxy (HTTP_PROXY overrides it)