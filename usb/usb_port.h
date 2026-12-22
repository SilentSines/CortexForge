#ifndef USB_PORT_H
#define USB_PORT_H

#include "hal.h"
#include "tusb.h"

void usb_port_init(uint8_t port, tusb_role_t role);
void usb_port_deinit(uint8_t port, tusb_role_t role);

#endif
