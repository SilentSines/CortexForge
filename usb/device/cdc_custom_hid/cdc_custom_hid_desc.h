#ifndef CDC_CUSTOM_HID_DESC_H
#define CDC_CUSTOM_HID_DESC_H

#include "tusb.h"
#include "class/cdc/cdc.h"
#include "class/hid/hid.h"

/* CDC endpoints and packet size */
#define CDC_PACKET 64

#define CDC_CMD 0x82
#define CDC_IN  0x81
#define CDC_OUT 0x01

/* Custom HID endpoints and packet size */
#define CUSTOM_HID_PACKET     64
#define CUSTOM_HID_INTERVAL   10
#define CUSTOM_HID_IN         0x83
#define CUSTOM_HID_OUT        0x03

/* Interfaces */
#define CDC_CTRL_IF_NUM       0
#define CDC_DATA_IF_NUM       1
#define CUSTOM_HID_IF_NUM     2

/* TUD_CDC_DESC_LEN includes the CDC IAD. TinyUSB skips each IAD before open. */
#define CDC_INTERFACE_LEN               (TUD_CDC_DESC_LEN - sizeof(tusb_desc_interface_assoc_t))
#define CUSTOM_HID_REPORT_LEN           34
#define CUSTOM_HID_INTERFACE_OFFSET     (TUD_CONFIG_DESC_LEN + TUD_CDC_DESC_LEN + sizeof(tusb_desc_interface_assoc_t))
#define CDC_CUSTOM_HID_CONFIG_TOTAL_LEN (CUSTOM_HID_INTERFACE_OFFSET + TUD_HID_INOUT_DESC_LEN)

/* String indices */
#define CDC_STR_MANUFACTURER       1
#define CDC_STR_PRODUCT            2
#define CDC_STR_SERIAL             3

const uint8_t *cdc_custom_hid_descriptor(uint8_t type, uint16_t *length);

#endif
