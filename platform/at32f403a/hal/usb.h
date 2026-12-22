#ifndef USB_H
#define USB_H

#define USBD_VENDOR_ID  0x2E3C

#define USB_HP_IRQ_HANDLER      USBFS_H_CAN1_TX_IRQHandler
#define USB_LP_IRQ_HANDLER      USBFS_L_CAN1_RX0_IRQHandler
#define USB_WAKEUP_IRQ_HANDLER  USBFSWakeUp_IRQHandler
#define USB_HAS_DP_PULLUP

typedef enum
{
    USB_ROLE_NONE,
    USB_ROLE_DEVICE,
    USB_ROLE_HOST
} usb_role_t;

void usb_init(uint8_t port, usb_role_t role);
void usb_deinit(uint8_t port, usb_role_t role);
void usb_set_dp_pullup(bool enable);
void usb_clear_wakeup_flag(void);
void usb_gen_serial(char serial[12]);

#endif
