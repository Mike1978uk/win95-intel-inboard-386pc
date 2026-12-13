# Does upstream BlueSCSI v2 update or restart from the host?

Checked 2026-12-13, web pages only. No upstream source was cloned; opcode facts come from the wiki
and `src/BlueSCSI_Toolbox.h` on `main`. For #50.

## Answer

No. Upstream has no host-triggered restart and no host-triggered firmware flash. A put-file to the SD
root exists, so our DBh BOOT (patch 0003) is the missing last step.

## What upstream has

- **Update routes: SD card and USB only.** A release file on the SD root is flashed by the bootloader
  at the next boot (v2025.07.07 or later); or hold the Pico button, plug USB, copy the `.uf2`.
  https://github.com/BlueSCSI/BlueSCSI-v2/wiki/Updating-Firmware
- **Toolbox opcodes D0h-DAh, none for reboot or update:** D0 list, D1 get, D2 count, D3/D4/D5
  send file prep/data/end, D6 debug, D7/D8/DA CD list/next/count, D9 metadata (incl. set working
  directory). DBh-DFh are free.
  https://github.com/BlueSCSI/BlueSCSI-v2/wiki/Toolbox-Developer-Docs ,
  https://raw.githubusercontent.com/BlueSCSI/BlueSCSI-v2/main/src/BlueSCSI_Toolbox.h
- **Put file to SD: yes**, and the working directory can be set to `/`; the developer page names
  firmware upload as the example. It says only that the working-directory override lasts "until a
  reset or a BlueSCSI reboot" and gives no way to cause one.
- **Host tools:** classic Mac Toolbox app (transfer, CD switcher, Wi-Fi desk accessory), DOS
  escsitoolbox (nielsmh), Amiga tools (paulroberthill, dlundqvist), Atari Wi-Fi desk accessory
  (Thorsten Otto, status and control). No Windows client. None is documented as flashing firmware.
  https://github.com/BlueSCSI/BlueSCSI-v2/wiki/Toolbox
- **Wi-Fi (Pico W / 2 W):** DaynaPORT/EtherTalk networking, set up through `bluescsi.ini` or the
  jcs.org Wi-Fi DA. No web page, management page or update page.
  https://github.com/BlueSCSI/BlueSCSI-v2/wiki/WiFi-DaynaPORT

## What upstream says it plans

- The 2025-June pre-release notes list, under "Coming Features": "Add the ability to update your
  BlueSCSI firmware via the BlueSCSI Toolbox ... without needing to access the SD card or USB",
  "Most of the work is done", pushed to 1 July 2025. A "BlueSCSI Web Toolbox" is under "Future",
  "mostly done".
  https://newreleases.io/project/github/BlueSCSI/BlueSCSI-v2/release/2025-June-PreRel
- Not shipped as far as the pages show: the 2026 opcode header has nothing for it. I did not read
  the 1 July release notes, so "dropped" versus "done elsewhere" is unchecked.

## Issues and PRs

- #77 "Updating Firmware with SD-Method doesn't work", closed 2025-07-08. Reporter's PowerBook unit is
  hard to open, so a remote path was the motive; thread never proposes a host command. Closest fit,
  but closed. https://github.com/BlueSCSI/BlueSCSI-v2/issues/77
- Merged around update/reboot, none host-triggered as far as titles and pages show: #417 verify the
  extracted firmware before rebooting to flash; #418 and #423 reboot into USB mass storage on Ultra
  Wide/SCA. https://github.com/BlueSCSI/BlueSCSI-v2/pull/417 (#423 page gave no detail on what
  triggers the reboot).
- #455 "provide .bin files for each release again", closed. #431 / PR #450 Wi-Fi PSK as hex, open.
- Nothing found asking for OTA over Wi-Fi, a W-board web interface, or a Toolbox reboot command.
  First pages of GitHub search only; pages 2-3 and Discussions not read.

## What our pieces add

- Patch 0003, DBh "BOOT" (CDB[1..4] must read BOOT; reset 2 s later so STATUS goes out): the
  missing restart. With D3-D5 put to `/`, a `.bin` is flashed by the existing bootloader, no SD
  removal, no button. Not on upstream.
- Planned, not built: a Pico-hosted web page with firmware upload
  (`docs/bluescsi_remote_ideas_2026_12_13.md`). Upstream has none.

## Where to reply

No open issue fits. #77 is closed and about the SD-method bug. Options are a new issue/PR for DBh, or
a comment on #77 pointing at it (owner decides). Before offering: read the 1 July 2025 release notes
and the Toolbox updater's fate, to avoid duplicating a shipped design.

## Not found

- Updating Firmware page: no Toolbox or remote route, no manual reboot step.
- Wi-Fi beta release page: no Toolbox, no web or management page.
- Toolbox wiki page: says nothing about firmware or reboot.
- Discord and forums: only tinkerdifferent search snippets seen; not read.
