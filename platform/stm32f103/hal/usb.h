#ifndef HAL_USB_H
#define HAL_USB_H

#define USBD_VENDOR_ID  0x0483

#define USB_HP_IRQ_HANDLER  USB_HP_CAN1_TX_IRQHandler
#define USB_LP_IRQ_HANDLER  USB_LP_CAN1_RX0_IRQHandler

typedef enum
{
    USB_ROLE_NONE,
    USB_ROLE_DEVICE,
    USB_ROLE_HOST
} usb_role_t;

void usb_init(uint8_t port, usb_role_t role);
void usb_deinit(uint8_t port, usb_role_t role);
void usb_gen_serial(char serial[12]);

#endif
