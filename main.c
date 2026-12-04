#include "hal.h"
#include "bsp.h"
#include "usbd.h"

int main(void)
{
    hal_init();
    bsp_init();

    while (1)
    {

    }
}   