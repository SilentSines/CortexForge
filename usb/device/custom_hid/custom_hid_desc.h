#ifndef CUSTOM_HID_DESC_H
#define CUSTOM_HID_DESC_H

#include <stdint.h>

#define CUSTOM_HID_PACKET     64
#define CUSTOM_HID_IN         0x81
#define CUSTOM_HID_OUT        0x01
#define CUSTOM_HID_INTERVAL   10
#define CUSTOM_HID_IF_NUM     0

#define USB_DESC_LEN_DEVICE     18
#define USB_DESC_LEN_CONFIG     9
#define USB_DESC_LEN_INTERFACE  9
#define USB_DESC_LEN_ENDPOINT   7
#define CUSTOM_HID_DESC_LEN     9
#define CUSTOM_HID_REPORT_LEN   34

#define CUSTOM_HID_CONFIG_TOTAL_LEN ( \
    USB_DESC_LEN_CONFIG + USB_DESC_LEN_INTERFACE + CUSTOM_HID_DESC_LEN + \
    USB_DESC_LEN_ENDPOINT + USB_DESC_LEN_ENDPOINT )

#define CUSTOM_HID_STR_MANUFACTURER  1
#define CUSTOM_HID_STR_PRODUCT       2
#define CUSTOM_HID_STR_SERIAL        3

const uint8_t *custom_hid_descriptor(uint8_t type, uint16_t *length);

#endif
