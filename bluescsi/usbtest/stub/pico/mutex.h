#pragma once
#include <stdint.h>
typedef int mutex_t;
inline bool mutex_try_enter(mutex_t *, uint32_t *) { return true; }
inline bool mutex_enter_timeout_ms(mutex_t *, uint32_t) { return true; }
inline void mutex_exit(mutex_t *) {}
