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
    }
}
