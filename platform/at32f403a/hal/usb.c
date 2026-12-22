#include "hal.h"

static void usb_clock48m_select(void)
{
    crm_usb_clock_source_select(CRM_USB_CLOCK_SOURCE_HICK);
    crm_periph_clock_enable(CRM_ACC_PERIPH_CLOCK, TRUE);
    acc_write_c1(7980);
    acc_write_c2(8000);
    acc_write_c3(8020);
    acc_calibration_mode_enable(ACC_CAL_HICKTRIM, TRUE);
}

void usb_init(uint8_t port, usb_role_t role)
{
    if (port != 0 || role != USB_ROLE_DEVICE)
    {    
        hal_error_handler();
    }

    usb_clock48m_select();
    crm_periph_clock_enable(CRM_USB_PERIPH_CLOCK, TRUE);
    crm_periph_reset(CRM_USB_PERIPH_RESET, TRUE);
    crm_periph_reset(CRM_USB_PERIPH_RESET, FALSE);

    /* Select the 512-byte packet memory at 0x40006000. */
    usb_usbbufs_enable(USB, FALSE);
    crm_usb_interrupt_remapping_set(CRM_USB_INT19_INT20);

    const uint32_t priority = NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 0, 0);
    NVIC_SetPriority(USBFS_H_CAN1_TX_IRQn, priority);
    NVIC_SetPriority(USBFS_L_CAN1_RX0_IRQn, priority);
    NVIC_SetPriority(USBFSWakeUp_IRQn, priority);
    NVIC_ClearPendingIRQ(USBFS_H_CAN1_TX_IRQn);
    NVIC_ClearPendingIRQ(USBFS_L_CAN1_RX0_IRQn);
    NVIC_ClearPendingIRQ(USBFSWakeUp_IRQn);
}

void usb_deinit(uint8_t port, usb_role_t role)
{
    if (port != 0 || role != USB_ROLE_DEVICE)
    {    
        hal_error_handler();
    }

    crm_periph_clock_enable(CRM_USB_PERIPH_CLOCK, FALSE);
    acc_calibration_mode_enable(ACC_CAL_HICKTRIM, FALSE);
    crm_periph_clock_enable(CRM_ACC_PERIPH_CLOCK, FALSE);
}

void usb_set_dp_pullup(bool enable)
{
    if (enable)
    {    
        usb_connect(USB);
    }
    else
    {    
        usb_disconnect(USB);
    }
}

void usb_clear_wakeup_flag(void)
{
    exint_flag_clear(EXINT_LINE_18);
}

void usb_gen_serial(char serial[12])
{
    const volatile uint32_t *uid = (const volatile uint32_t *)0x1FFFF7E8;
    const uint32_t words[] = { uid[0] + uid[2], uid[1] };
    for (unsigned i = 0; i < 12; ++i)
    {
        unsigned shift = 28 - 4 * (i % 8);
        serial[i] = "0123456789ABCDEF"[(words[i / 8] >> shift) & 15];
    }
}
