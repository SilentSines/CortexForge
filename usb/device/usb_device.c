#include "usb_device.h"
#include "usb_device_conf.h"
 
void usbd_init(void)
{
    usbd_bus_init(&USBD_CLASS_HANDLER, &USBD_DESC_HANDLER);
}

void usbd_deinit(void)
{
    usbd_bus_deinit();
}

void usbd_monitor(void)
{
    USBD_MONITOR_FUNC();
}

bool usbd_is_connected(void)
{
    return usbd_is_configured();
}