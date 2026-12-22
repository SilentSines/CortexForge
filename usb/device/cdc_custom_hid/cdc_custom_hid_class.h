#ifndef CDC_CUSTOM_HID_CLASS_H
#define CDC_CUSTOM_HID_CLASS_H

#include "tusb.h"
#include "device/usbd_pvt.h"

void cdc_custom_hid_reset(void);
bool cdc_custom_hid_start_rx(uint8_t address);
void cdc_custom_hid_out_done(uint8_t address, uint32_t length);

extern const usbd_class_driver_t cdc_custom_hid_class_handler;

#endif
