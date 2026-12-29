rm -rf /root/usbtest/sd /tmp/o* /tmp/*.img; cp -r /mnt/c/bs/P2H21bt/_deps/sdfat-src/src /root/usbtest/sd
cp -r /mnt/c/bs/usbtest/*.* /mnt/c/bs/usbtest/stub /root/usbtest/
cat > /root/usbtest/sd/ArduinoCompat/Arduino.h <<'X'
#pragma once
#include <stdint.h>
#include <string.h>
#include <strings.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#define SS 0
class __FlashStringHelper {};
inline uint32_t millis() { return 0; }
inline void delay(uint32_t) {}
inline void delayMicroseconds(uint32_t) {}
X
cat > /root/usbtest/sd/common/FsBlockDevice.h <<'X'
#pragma once
#include "SysCall.h"
#include "FsBlockDeviceInterface.h"
typedef FsBlockDeviceInterface FsBlockDevice;
X
sh /root/usbtest/run.sh $1 $2 2>&1 | grep -E "error|^[a-z0-9]+ (ran|full|fail|lock)|built|ERROR|runtime" | cut -c1-600 | sort -u | head -90
