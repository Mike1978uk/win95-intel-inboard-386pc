# RAWGET.EXE - one HTTP request line to a proxy, from Windows 95

Sends `GET <request-target> HTTP/1.0` (`HTTP/1.1` with a fifth argument `1.1`, as MicroWeb asks) to `<ip>:<port>`, saves the whole reply to a file, and prints
the status line and byte count. It tests the BlueSCSI proxy's request forms from the 5160; the
agent's own `download` cannot, because it only fetches directly.

```
RAWGET <ip> <port> <request-target> <outfile> [1.1 [user-agent]]
RAWGET 172.31.86.1 8080 https://example.com/ C:\WINDOWS\TEMP\R1.TXT
```

Winsock 1.1, no C runtime (imports KERNEL32, USER32, WSOCK32). First used 2026-12-21: firmware 0076,
all three forms (`https://host/`, `/https://host/`, `http://host/`) returned 200 with the page intact.
Firmware 0077: asked in 1.1, an unsized reply comes back chunked and ends with the zero chunk
(www.google.com, ~90 KB: 90 chunks over http, 102 over https, page complete); asked in 1.0, unchanged.

Build (MSYS2 MinGW32, `C:\msys64\mingw32\bin` on `PATH`):

```
gcc -Os -Wall -Wextra -march=i386 -mno-sse -ffreestanding -fno-builtin \
  -fno-tree-loop-distribute-patterns -fno-stack-protector -fno-asynchronous-unwind-tables \
  -nostdlib -o RAWGET.EXE rawget.c \
  -Wl,--entry=_entry,--subsystem,console:4.0,--major-os-version,4,--minor-os-version,0,--major-image-version,1,--file-alignment,512,--section-alignment,4096,--disable-dynamicbase,--disable-nxcompat,--disable-reloc-section \
  -lwsock32 -lkernel32 -luser32 -lgcc
```
