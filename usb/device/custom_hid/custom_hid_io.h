#ifndef CUSTOM_HID_IO_H
#define CUSTOM_HID_IO_H

#include <stdbool.h>
#include <stdint.h>

/* Call from the same main loop as usbd_monitor(). */
void custom_hid_monitor(void);

/* One call queues one report. Keep at most 63 bytes and drop new reports when full. */
void usbd_custom_hid_send(const uint8_t *buf, uint32_t size);
void usbd_custom_hid_send_byte(uint8_t data);

/* Read the payload stream without length bytes or padding. */
uint32_t usbd_custom_hid_recv(uint8_t *buf, uint32_t size);
bool usbd_custom_hid_recv_byte(uint8_t *data);
bool usbd_custom_hid_peek_rx(uint8_t *buf, uint32_t size);
void usbd_custom_hid_discard_rx(uint32_t size);
void usbd_custom_hid_clr_tx(void);
void usbd_custom_hid_clr_rx(void);

/* An in-flight IN report is no longer in the TX queue. */
bool usbd_custom_hid_empty(void);
bool usbd_custom_hid_available(void);

#endif
