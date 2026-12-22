#include "hal.h"

static void usb_clock48m_select(void)
{
    /* system_clock_config uses the PLL as SYSCLK. */
    if (__HAL_RCC_GET_SYSCLK_SOURCE() != RCC_SYSCLKSOURCE_STATUS_PLLCLK)
    {    
        hal_error_handler();
    }

    switch (HAL_RCC_GetSysClockFreq())
    {
        case 72000000: __HAL_RCC_USB_CONFIG(RCC_USBCLKSOURCE_PLL_DIV1_5); break;
        case 48000000: __HAL_RCC_USB_CONFIG(RCC_USBCLKSOURCE_PLL); break;
        default: hal_error_handler(); break;
    }
}

void usb_init(uint8_t port, usb_role_t role)
{
    if (port != 0 || role != USB_ROLE_DEVICE)
    {    
        hal_error_handler();
    }

    usb_clock48m_select();
    __HAL_RCC_USB_CLK_ENABLE();
    __HAL_RCC_USB_FORCE_RESET();
    __HAL_RCC_USB_RELEASE_RESET();

    HAL_NVIC_SetPriority(USB_HP_CAN1_TX_IRQn, 0, 0);
    HAL_NVIC_SetPriority(USB_LP_CAN1_RX0_IRQn, 0, 0);
    HAL_NVIC_ClearPendingIRQ(USB_HP_CAN1_TX_IRQn);
    HAL_NVIC_ClearPendingIRQ(USB_LP_CAN1_RX0_IRQn);
}

void usb_deinit(uint8_t port, usb_role_t role)
{
    if (port != 0 || role != USB_ROLE_DEVICE)
    {    
        hal_error_handler();
    }

    __HAL_RCC_USB_CLK_DISABLE();
}

void usb_gen_serial(char serial[12])
{
    const uint32_t words[] = { HAL_GetUIDw0() + HAL_GetUIDw2(), HAL_GetUIDw1() };
    for (unsigned i = 0; i < 12; ++i)
    {
        unsigned shift = 28 - 4 * (i % 8);
        serial[i] = "0123456789ABCDEF"[(words[i / 8] >> shift) & 15];
    }
}
