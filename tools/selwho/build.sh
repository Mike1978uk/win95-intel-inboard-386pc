#!/bin/sh
# Builds SELWHO.EXE with the 32-bit MSYS2 gcc. SELWHO 33F prints what a 16-bit selector points at and
# saves it as C:\WINDOWS\TEMP\SEL.BIN, to find which file the code of a blue screen belongs to.
PATH=/c/msys64/mingw32/bin:$PATH
gcc.exe -Os -march=i386 -nostdlib -ffreestanding -fno-builtin -Wl,--subsystem,console:4.0 -Wl,-e,_entry -s \
    -o SELWHO.EXE selwho.c -lkernel32 -luser32
