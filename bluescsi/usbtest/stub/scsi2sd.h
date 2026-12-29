#pragma once
#include <stdint.h>
enum { BUS_FREE, BUS_BUSY, DATA_IN };
struct ScsiDev { int phase; uint8_t cdb[12]; uint32_t dataPtr, dataLen; uint8_t data[65536]; };
extern ScsiDev scsiDev;
