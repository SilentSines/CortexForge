#ifndef CUSTOM_HID_CLASS_H
#define CUSTOM_HID_CLASS_H

#include "tusb.h"
#include "device/usbd_pvt.h"

void custom_hid_reset(void);
bool custom_hid_start_rx(void);
void custom_hid_out_done(uint32_t length);

extern const usbd_class_driver_t custom_hid_class_handler;

#endif
