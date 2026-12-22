#ifndef CDC_CLASS_H
#define CDC_CLASS_H

#include "tusb.h"
#include "device/usbd_pvt.h"

void cdc_reset(void);
bool cdc_start_rx(void);
void cdc_out_done(uint16_t length);

extern const usbd_class_driver_t cdc_class_handler;

#endif
