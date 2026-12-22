#include "usb_port.h"

static usb_role_t to_hal_role(tusb_role_t role)
{
    switch (role)
    {
        case TUSB_ROLE_DEVICE: return USB_ROLE_DEVICE;
        case TUSB_ROLE_HOST:   return USB_ROLE_HOST;
        default:               return USB_ROLE_NONE;
    }
}

uint32_t tusb_time_millis_api(void)
{
    return millis();
}

void usb_port_init(uint8_t port, tusb_role_t role)
{
    const tusb_rhport_init_t config = {.role = role, .speed = TUSB_SPEED_FULL};

    usb_init(port, to_hal_role(role));
    if (!tusb_init(port, &config))
    {    
        hal_error_handler();
    }
}

void usb_port_deinit(uint8_t port, tusb_role_t role)
{
    if (tusb_deinit(port))
    {    
        usb_deinit(port, to_hal_role(role));
    }
}
