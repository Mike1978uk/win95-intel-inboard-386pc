# Network security for an old PC on a modern network

What our network pieces expose, and what to do about it. Reviewed 2026-12-23. Update it with every feature that
listens, fetches or stores a secret.

## What listens

| Service | Where | Who can reach it | Protection |
|---|---|---|---|
| V9x remote agent, TCP 9869 (optional) | the PC | Everyone on the same network | None unless `allowed_client=` is set ([its SECURITY.md](https://github.com/Mike1978uk/V9x-Remote-Agent/blob/main/SECURITY.md)): it runs programs, reads and writes files, restarts |
| Windows file sharing, TCP 139 | the PC, if installed | Everyone on the same network | Exposes only folders you share: share none you do not need |
| Web proxy, 172.31.86.1:8080 | BlueSCSI | That PC only | Listens on an address that exists only on the PC's side |
| Printing, web fetches, clock | BlueSCSI | Nobody: outgoing only | - |

## What is stored

| Secret | Where | Protection |
|---|---|---|
| Wi-Fi password | `bluescsi.ini`, plain text on the SD card | Not readable or writable from the PC (firmware patch 0066), masked in logs. Anyone holding the SD card can read it |
| Headset keys | same file | same |

## What to do

1. **Forward no router port to the PC**, 9869 above all. Without one, the internet cannot connect to it.
2. **Decide who may use the remote agent.** On a home network you trust, leaving it open is a reasonable choice. Otherwise:
   - run it only while you need it, which works with changing (DHCP) addresses;
   - or set `allowed_client=` to one PC's address. That address must then never change, so it needs a reservation in the
     router. A wrong one locks you out: have a way back first.
   - Not built, ideas that would suit DHCP: a password, or accepting only the local network.
3. **Treat the PC as a public computer.** The BlueSCSI hands it decrypted pages, and Windows 95 does not protect programs from
   each other: no banking, no passwords used elsewhere.
4. **Delete copies of `bluescsi.ini`** made on the PC with older firmware: they hold the Wi-Fi password.

## Known limits

- **Any program on the PC can flash the BlueSCSI.** Firmware files carry no signature. "Update BlueSCSI" shows both versions,
  warns and asks twice, and the BlueSCSI checks that the file is whole and for its board. That stops mistakes, not a
  program that sends the same commands itself.
- The proxy checks certificates against public authorities and refuses bad ones. The printer connection accepts a
  self-signed one, as printers have nothing else; it carries print data only.
- The broadcast and multicast filters (0071, 0072) are for speed. They stop nobody from connecting.

## Rules for what we build

- A feature that listens (phone as keyboard, web page on the BlueSCSI, remote desktop, network disk) needs a password and
  is off until switched on.

Not checked: the radio's and USB network chips' own firmware.
