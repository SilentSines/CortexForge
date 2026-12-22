#ifndef CDC_DESC_H
#define CDC_DESC_H

#include "tusb.h"
#include "class/cdc/cdc.h"

/* CDC endpoints and packet size */
#define CDC_PACKET 64

#define CDC_CMD 0x81
#define CDC_IN  0x82
#define CDC_OUT 0x02

/* CDC interfaces */
#define CDC_CTRL_IF_NUM       0
#define CDC_DATA_IF_NUM       1

/* TinyUSB skips the CDC IAD before open. */
#define CDC_INTERFACE_LEN     (TUD_CDC_DESC_LEN - sizeof(tusb_desc_interface_assoc_t))
#define CDC_CONFIG_TOTAL_LEN  (TUD_CONFIG_DESC_LEN + TUD_CDC_DESC_LEN)

/* String indices */
#define CDC_STR_MANUFACTURER       1
#define CDC_STR_PRODUCT            2
#define CDC_STR_SERIAL             3

#endif
