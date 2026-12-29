#pragma once
#include <tusb.h>
#define MSC_CBW_SIGNATURE 0x43425355u
enum { MSC_CSW_STATUS_PASSED = 0 };
enum { MSC_REQ_RESET = 255 };
typedef struct { uint32_t signature, tag, total_bytes; uint8_t dir, lun, cmd_len, command[16]; } msc_cbw_t;
typedef struct { uint32_t signature, tag, data_residue; uint8_t status; } msc_csw_t;
typedef struct { const msc_cbw_t *cbw; const msc_csw_t *csw; void *scsi_data; uintptr_t user_arg; } tuh_msc_complete_data_t;
typedef bool (*tuh_msc_complete_cb_t)(uint8_t, const tuh_msc_complete_data_t *);
bool tuh_msc_scsi_command(uint8_t, const msc_cbw_t *, void *, tuh_msc_complete_cb_t, uintptr_t);
bool tuh_msc_mounted(uint8_t);
uint8_t tuh_msc_get_maxlun(uint8_t);
bool tuh_msc_abort(uint8_t, uint8_t *, uint8_t *, uint8_t *);
