#!/bin/sh
# run.sh SEEDS STEPS: every volume type, checked by exfatprogs/dosfstools and by a reader that shares no code with SdFat
cd /root/usbtest || exit 1
A="-DENABLE_ARDUINO_FEATURES=0 -DENABLE_ARDUINO_SERIAL=0 -DENABLE_ARDUINO_STRING=0 -DFILE_COPY_CONSTRUCTOR_SELECT=FILE_COPY_CONSTRUCTOR_PUBLIC -DSPI_DRIVER_SELECT=3"
S=/root/usbtest/sd; g++ -g -O1 -w -fpermissive -fsanitize=address,undefined $A -Istub -I$S -I$S/common -I/mnt/c/bs/src/lib/BlueSCSI_platform_RP2MCU -o t test.cpp $S/ExFatLib/*.cpp $S/FatLib/*.cpp $S/FsLib/*.cpp $S/common/*.cpp || exit 1
echo built
bad=0
one() { # type mode seed steps
  i=/tmp/$1$2$3.img; m=/tmp/$1$2$3.txt; rm -f $i
  case $1 in
   exfat) truncate -s 256M $i; mkfs.exfat -q -c 32K $i >/dev/null;;
   exfat4k) truncate -s 64M $i; mkfs.exfat -q -c 4K $i >/dev/null;;
   fat32) truncate -s 300M $i; mkfs.vfat -F32 -s 8 $i >/dev/null;;
   fat16) truncate -s 64M $i; mkfs.vfat -F16 -s 4 $i >/dev/null;;
   fat16s) truncate -s 20M $i; mkfs.vfat -F16 -s 4 $i >/dev/null;;
   exfats) truncate -s 20M $i; mkfs.exfat -q -c 4K $i >/dev/null;;
  esac
  SEED=$3 timeout 100 ./t $i $2 $4 $m > /tmp/o$1$2$3 2>&1; r=$?; o=$(tail -1 /tmp/o$1$2$3)
  if [ $r != 0 ]; then echo "$1 $2 $3 PROGRAM: $o"; grep -m3 "ERROR\|runtime\|usb_storage" /tmp/o$1$2$3; return 1; fi
  if [ $2 = fail ] || [ $2 = locked ]; then echo "$1 $2 $3 $o"; rm -f $i; return 0; fi
  case $1 in ex*) c=$(fsck.exfat -n $i 2>&1); r=$?;; *) c=$(fsck.vfat -n $i 2>&1); r=$?;; esac
  if [ $r != 0 ]; then echo "$1 $2 $3 FSCK: $c" | head -12; return 1; fi
  v=$(python3 check.py $i $m $1 2>&1) || { echo "$1 $2 $3 CONTENT: $v" | tail -4; return 1; }
  echo "$1 $2 $3 ok: $o; $v"; rm -f $i
}
for t in exfat exfat4k fat32 fat16; do for s in $(seq $1); do one $t random $s $2 & done; done
for t in exfats fat16s; do one $t full 1 0 & done; for t in exfat fat32 fat16; do one $t locked 1 0 & for s in 1 2 3 4 5 6; do one $t fail $s 300 & done; done; wait
