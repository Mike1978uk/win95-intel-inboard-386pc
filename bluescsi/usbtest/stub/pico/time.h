#pragma once
#include <stdint.h>
typedef uint64_t absolute_time_t;
absolute_time_t get_absolute_time();
inline uint32_t to_ms_since_boot(absolute_time_t t) { return t / 1000; }
inline uint32_t time_us_32() { return get_absolute_time(); }
