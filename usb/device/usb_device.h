#ifndef USB_DEVICE_H
#define USB_DEVICE_H

#include "usb_port.h"
#include "usb_device_conf.h"

void usbd_init(void);
void usbd_deinit(void);
void usbd_monitor(void);
bool usbd_is_connected(void);

#endif