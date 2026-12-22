#ifndef CUSTOM_HID_DESC_H
#define CUSTOM_HID_DESC_H

#include "tusb.h"
#include "class/hid/hid.h"

#define CUSTOM_HID_PACKET     64
#define CUSTOM_HID_IN         0x81
#define CUSTOM_HID_OUT        0x01
#define CUSTOM_HID_INTERVAL   10
#define CUSTOM_HID_IF_NUM     0

#define CUSTOM_HID_REPORT_LEN        34
#define CUSTOM_HID_CONFIG_TOTAL_LEN  (TUD_CONFIG_DESC_LEN + TUD_HID_INOUT_DESC_LEN)

#define CUSTOM_HID_STR_MANUFACTURER  1
#define CUSTOM_HID_STR_PRODUCT       2
#define CUSTOM_HID_STR_SERIAL        3

const uint8_t *custom_hid_descriptor(uint8_t type, uint16_t *length);

#endif
