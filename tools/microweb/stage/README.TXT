MicroWeb+ on the 5160 - quick reference
=======================================

Boot menu: pick MWEB (DOS only, no agent: keyboard and mouse are yours).
EXIT at the C:\MWEB prompt restarts into Windows.

  MWEB [url]          browse; starts in the mode chosen last (first time: 800x600)
  MWEB SAFE [url]     640x480 16 colours, and keep it - use this if the screen
                      stays blank after a mode change (press Esc first)
  MWEB PICK [url]     MicroWeb's mode menu at start-up; the choice is kept
  MWEB STOCK [url]    MicroWeb 2.1 as released, 640x480 (fallback)
  MWEB HELP           this page

In the browser:
  F9          display mode page: click a mode, the browser restarts in it
              on the same page and keeps it next time
  F6, Ctrl+L  address bar        F5  reload        Backspace  back
  F3          hide/show title and status bars    F2  invert colours
  Esc         quit

Modes worth using on this card (ATI Graphics Ultra):
  t  800x600 16 colours (ATI mode 6Ah)   - default, same size as Windows
  u  800x600 16 colours (VESA 102h)      - same, for other SVGA cards
  i  640x480 16 colours (VGA)            - safe, works on any VGA
A mode the card refuses starts in 640x480 by itself. A mode the screen
cannot show stays blank: Esc, then MWEB SAFE.

Settings: C:\MWEB\MWEB.CFG (line 1 mode letter, line 2 page to reopen).
Delete it to start over at 800x600.