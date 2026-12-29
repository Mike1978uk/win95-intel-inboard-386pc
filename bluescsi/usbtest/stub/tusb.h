#pragma once
#include <stdint.h>
#include <stddef.h>
#define CFG_TUH_MSC_MAXLUN 4
#define CFG_TUH_DEVICE_MAX 4
#define TUSB_DIR_IN_MASK 0x80
enum { TUSB_REQ_CLEAR_FEATURE = 1 };
enum { XFER_RESULT_SUCCESS = 0 };
typedef struct { uint8_t bmRequestType, bRequest; uint16_t wValue, wIndex, wLength; } tusb_control_request_t;
struct tuh_xfer_t;
typedef void (*tuh_xfer_cb_t)(tuh_xfer_t *);
struct tuh_xfer_t { uint8_t daddr; int result; const tusb_control_request_t *setup; tuh_xfer_cb_t complete_cb; };
bool tuh_control_xfer(tuh_xfer_t *);
void tuh_task();
