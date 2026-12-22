#ifndef CDC_CLASS_H
#define CDC_CLASS_H

#include "tusb.h"
#include "device/usbd_pvt.h"

#define CDC_LINE_CODING_SIZE  7

#define CDC_REQ_SET_LINE_CODING        0x20
#define CDC_REQ_GET_LINE_CODING        0x21
#define CDC_REQ_SET_CONTROL_LINE_STATE 0x22
#define CDC_REQ_SEND_BREAK             0x23

void cdc_reset(void);
bool cdc_start_rx(void);
void cdc_out_done(uint16_t length);

extern const usbd_class_driver_t cdc_class_handler;

#endif