#include "usb_device.h"
#include USBD_CLASS_HEADER

#ifdef USB_HAS_DP_PULLUP
#include "device/dcd.h"

void dcd_connect(uint8_t rhport)
{
    (void)rhport;
    usb_set_dp_pullup(true);
}

void dcd_disconnect(uint8_t rhport)
{
    (void)rhport;
    usb_set_dp_pullup(false);
}
#endif

#ifdef USB_HP_IRQ_HANDLER
void USB_HP_IRQ_HANDLER(void)
{
    tusb_int_handler(TUD_OPT_RHPORT, true);
}
#endif

#ifdef USB_LP_IRQ_HANDLER
void USB_LP_IRQ_HANDLER(void)
{
    tusb_int_handler(TUD_OPT_RHPORT, true);
}
#endif

#ifdef USB_WAKEUP_IRQ_HANDLER
void USB_WAKEUP_IRQ_HANDLER(void)
{
    usb_clear_wakeup_flag();
    tusb_int_handler(TUD_OPT_RHPORT, true);
}
#endif

const usbd_class_driver_t *usbd_app_driver_get_cb(uint8_t *count)
{
    *count = 1;
    return &USBD_CLASS_HANDLER;
}

void usbd_init(void)
{
    if (!tud_inited())
        usb_port_init(TUD_OPT_RHPORT, TUSB_ROLE_DEVICE);
}

void usbd_deinit(void)
{
    if (tud_inited())
        usb_port_deinit(TUD_OPT_RHPORT, TUSB_ROLE_DEVICE);
}

void usbd_monitor(void)
{
    tud_task();
    USBD_MONITOR_FUNC();
}

bool usbd_is_connected(void)
{
    return tud_mounted();
}