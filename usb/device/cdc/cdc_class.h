#ifndef CDC_CLASS_H
#define CDC_CLASS_H

#define CDC_LINE_CODING_SIZE  7

#define CDC_REQ_GET_STATUS             0x00
#define CDC_REQ_GET_INTERFACE          0x0A
#define CDC_REQ_SET_INTERFACE          0x0B

#define CDC_REQ_SET_LINE_CODING        0x20
#define CDC_REQ_GET_LINE_CODING        0x21
#define CDC_REQ_SET_CONTROL_LINE_STATE 0x22
#define CDC_REQ_SEND_BREAK             0x23

void cdc_reset(void);
bool cdc_start_rx(void);
void cdc_in_done(uint8_t address);
void cdc_out_done(uint8_t address, uint16_t length);

extern const usbd_class_ops_t cdc_class_handler;

#endif
