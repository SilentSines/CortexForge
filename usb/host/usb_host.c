#include "usb_host.h"
#include "usb_port.h"

void usbh_init(void)
{
    if (!tuh_inited())
        usb_port_init(TUH_OPT_RHPORT, TUSB_ROLE_HOST);
}

void usbh_deinit(void)
{
    if (tuh_inited())
        usb_port_deinit(TUH_OPT_RHPORT, TUSB_ROLE_HOST);
}

void usbh_monitor(void)
{
    tuh_task();
}
