#include "hal.h"
#include "bsp.h"
#include "usb_device.h"

int main(void)
{
    hal_init();
    bsp_init();
    usbd_init();
    
    while (1)
    {
        usbd_monitor();
        uint8_t data;
        if (usbd_cdc_recv_byte(&data))
        {
            usbd_cdc_send_byte(data);
        }
        if (usbd_custom_hid_recv_byte(&data))
        {
            usbd_custom_hid_send_byte(data);
        }
    }
}
