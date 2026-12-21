#include "hal.h"

static usbd_core_type core;
static const usbd_class_ops_t *class_ops;
static const usbd_desc_table_t *descriptors;

/* The AT driver copies whole halfwords before calling control_out. */
static uint8_t ep0_packet[USB_MAX_EP0_SIZE];
static uint8_t *ep0_destination;

static usb_sts_type configure(void *dev)
{
    (void)dev;
    class_ops->configure();
    if (core.ept0_sts == USB_EPT0_STALL)
    {
        core.dev_config = 0;
        core.conn_state = USB_CONN_STATE_ADDRESSED;
        return USB_FAIL;
    }
    return USB_OK;
}

static usb_sts_type clear_config(void *dev)
{
    (void)dev;
    ep0_destination = NULL;
    core.remote_wakup = 0;
    core.config_status = (descriptors->config[7] & 0x40) ? USB_CONF_SELF_POWERED : 0;
    class_ops->reset();
    return USB_OK;
}

static usb_ept_info *endpoint(uint8_t address)
{
    uint8_t number = address & 0x7F;
    if (!number || number >= USB_EPT_MAX_NUM)
        return NULL;
    return (address & 0x80) ? &core.ept_in[number] : &core.ept_out[number];
}

/* AT clears the toggle but leaves the transfer status unchanged. */
static void restore_transfer(uint8_t address)
{
    usb_ept_info *ep = endpoint(address);
    if (!ep || !ep->maxpacket)
        return;

    if (address & 0x80)
    {
        USB_SET_TXSTS(ep->eptn, (ep->trans_buf ? USB_TX_VALID : USB_TX_NAK));
    }
    else
    {
        USB_SET_RXSTS(ep->eptn, (ep->trans_buf ? USB_RX_VALID : USB_RX_NAK));
    }
}

static usb_sts_type setup(void *dev, usb_setup_type *s)
{
    (void)dev;
    ep0_destination = NULL;

    if ((s->bmRequestType == 0x00 || s->bmRequestType == 0x02) &&
        (s->bRequest == USB_STD_REQ_CLEAR_FEATURE || s->bRequest == USB_STD_REQ_SET_FEATURE))
    {
        if (s->bmRequestType == 0x02 && s->bRequest == USB_STD_REQ_CLEAR_FEATURE)
            restore_transfer((uint8_t)s->wIndex);
        return USB_OK;
    }

    usbd_setup_pkt_t req = {s->bmRequestType, s->bRequest, s->wValue, s->wIndex, s->wLength};
    if (!usbd_is_configured() || !class_ops->setup(&req))
    {
        usbd_ctrl_stall();
        return USB_FAIL;
    }
    return USB_OK;
}

static usb_sts_type control_in(void *dev)
{
    (void)dev;
    if (class_ops->control_in && (core.setup.bmRequestType & 0x60))
        class_ops->control_in();
    return USB_OK;
}

static usb_sts_type control_out(void *dev)
{
    uint16_t length = (uint16_t)usbd_get_recv_len(dev, 0);
    if (!ep0_destination || length != core.setup.wLength)
    {
        usbd_ctrl_stall();
        return USB_FAIL;
    }
    memcpy(ep0_destination, ep0_packet, length);
    ep0_destination = NULL;
    class_ops->control_out(length);
    return USB_OK;
}

static usb_sts_type data_in(void *dev, uint8_t number)
{
    (void)dev;
    core.ept_in[number].trans_buf = NULL;
    class_ops->data_in(number | 0x80);
    return USB_OK;
}

static usb_sts_type data_out(void *dev, uint8_t number)
{
    core.ept_out[number].trans_buf = NULL;
    class_ops->data_out(number, (uint16_t)usbd_get_recv_len(dev, number));
    return USB_OK;
}

static usb_sts_type sof(void *dev)
{
    (void)dev;
    if (usbd_is_configured() && class_ops->sof)
        class_ops->sof();
    return USB_OK;
}

static usb_sts_type event(void *dev, usbd_event_type kind)
{
    if (kind == USBD_RESET_EVENT)
    {
        core.dev_config = 0;
        core.device_addr = 0;
        core.ept0_sts = USB_EPT0_IDLE;
        return clear_config(dev);
    }
    if (kind == USBD_SUSPEND_EVENT && class_ops->suspend)
        class_ops->suspend();
    if (kind == USBD_WAKEUP_EVENT && class_ops->resume)
        class_ops->resume();
    return USB_OK;
}

static usbd_class_handler class_handlers =
{
    .init_handler = configure,
    .clear_handler = clear_config,
    .setup_handler = setup,
    .ept0_tx_handler = control_in,
    .ept0_rx_handler = control_out,
    .in_handler = data_in,
    .out_handler = data_out,
    .sof_handler = sof,
    .event_handler = event
};

static usbd_desc_t *descriptor(const uint8_t *bytes, uint16_t size)
{
    static uint8_t padded[256];
    static usbd_desc_t view;
    if (!bytes || size < 2 || ((size & 1) && size >= sizeof(padded)))
    {
        usbd_ctrl_stall();
        return NULL;
    }
    if (size & 1)
    {
        memcpy(padded, bytes, size);
        padded[size] = 0;
        bytes = padded;
    }
    view.descriptor = (uint8_t *)bytes;
    view.length = size;
    return &view;
}

static usbd_desc_t *device_desc(void)
{
    return descriptor(descriptors->device, descriptors->device_size);
}

static usbd_desc_t *config_desc(void)
{
    return descriptor(descriptors->config, descriptors->config_size);
}

static usbd_desc_t *string_desc(void)
{
    const uint8_t *bytes = descriptors->string((uint8_t)core.setup.wValue);
    return descriptor(bytes, bytes ? bytes[0] : 0);
}

static usbd_desc_handler desc_handlers =
{
    .get_device_descriptor = device_desc,
    .get_device_configuration = config_desc,
    .get_device_lang_id = string_desc,
    .get_device_manufacturer_string = string_desc,
    .get_device_product_string = string_desc,
    .get_device_serial_string = string_desc,
    .get_device_interface_string = string_desc,
    .get_device_config_string = string_desc
};

static void usb_clock48m_select(void)
{
    crm_usb_clock_source_select(CRM_USB_CLOCK_SOURCE_HICK);
    crm_periph_clock_enable(CRM_ACC_PERIPH_CLOCK, TRUE);
    acc_write_c1(7980);
    acc_write_c2(8000);
    acc_write_c3(8020);
    acc_calibration_mode_enable(ACC_CAL_HICKTRIM, TRUE);
}

void usbd_bus_init(const usbd_class_ops_t *ops, const usbd_desc_table_t *desc)
{
    if (!ops || !ops->configure || !ops->reset || !ops->setup || !ops->control_out ||
        !ops->data_in || !ops->data_out || !desc || !desc->device || !desc->string ||
        desc->device_size < USB_DEVICE_DESC_LEN || !desc->config ||
        desc->config_size < USB_DEVICE_CFG_DESC_LEN || desc->config_size > 256)
    {
        hal_error_handler();
        return;
    }

    usbd_bus_deinit();
    class_ops = ops;
    descriptors = desc;
    usbd_bus_connect();
}

void usbd_bus_deinit(void)
{
    usbd_bus_disconnect();
    class_ops = NULL;
    descriptors = NULL;
}

void usbd_bus_connect(void)
{
    if (!class_ops || core.class_handler)
        return;

    NVIC_DisableIRQ(USBD_IRQN);
    usb_clock48m_select();
    crm_periph_clock_enable(CRM_USB_PERIPH_CLOCK, TRUE);
    crm_periph_reset(CRM_USB_PERIPH_RESET, TRUE);
    crm_periph_reset(CRM_USB_PERIPH_RESET, FALSE);
    usbd_core_init(&core, USB, &class_handlers, &desc_handlers, 0);
    if (!class_ops->sof)
        usb_interrupt_enable(USB, USB_SOF_INT, FALSE);
    NVIC_ClearPendingIRQ(USBD_IRQN);
    nvic_irq_enable(USBD_IRQN, 0, 0);
    usbd_connect(&core);
}

void usbd_bus_disconnect(void)
{
    if (!core.class_handler)
        return;

    NVIC_DisableIRQ(USBD_IRQN);
    usbd_disconnect(&core);
    if (core.dev_config)
        clear_config(&core);
    memset(&core, 0, sizeof(core));
    NVIC_ClearPendingIRQ(USBD_IRQN);
    crm_periph_clock_enable(CRM_USB_PERIPH_CLOCK, FALSE);
    acc_calibration_mode_enable(ACC_CAL_HICKTRIM, FALSE);
    crm_periph_clock_enable(CRM_ACC_PERIPH_CLOCK, FALSE);
}

bool usbd_is_configured(void)
{
    return usbd_connect_state_get(&core) == USB_CONN_STATE_CONFIGURED;
}

bool usbd_is_suspended(void)
{
    return usbd_connect_state_get(&core) == USB_CONN_STATE_SUSPENDED;
}

usbd_speed_t usbd_get_speed(void)
{
    return USBD_SPEED_TYPE_FULL;
}

usbd_trans_status_t usbd_bus_remote_wakeup(void)
{
    /* Remote wakeup is not enabled in the current device configuration. */
    return USBD_TRANS_ERROR;
}

/* AT opens OUT as VALID before the class has provided a buffer. */
static void prepare_out(usb_ept_info *ep)
{
    USB_SET_RXSTS(ep->eptn, USB_RX_NAK);
    /* This version of BLK2 adds an extra halfword for even lengths. */
    if (ep->maxpacket <= 62)
    {
        USB_SET_RXLEN(ep->eptn, (ep->maxpacket - 2));
    }
}

/* AT endpoint calls return void. Completion is reported by the IRQ callbacks. */
usbd_trans_status_t usbd_ep_open(uint8_t address, trans_ep_type_t type, uint16_t size)
{
    usb_ept_info *ep = endpoint(address);
    usb_ept_info *other = endpoint(address ^ 0x80); /* Shared type register. */
    if (!usbd_is_configured() || !ep || !other || !size || size > 64 ||
        (type != TRANS_EP_TYPE_BULK && type != TRANS_EP_TYPE_INTERRUPT) ||
        (!(address & 0x80) && (size & 1)) ||
        (other->maxpacket && other->trans_type != (uint8_t)type))
        return USBD_TRANS_ERROR;
    if (ep->maxpacket)
        return USBD_TRANS_BUSY;

    usbd_ept_open(&core, address, (uint8_t)type, size);
    ep->stall = 0;
    ep->maxpacket = size; /* Preserve the requested limit after PMA rounding. */
    if (!(address & 0x80))
        prepare_out(ep);
    return USBD_TRANS_OK;
}

void usbd_ep_close(uint8_t address)
{
    usb_ept_info *ep = endpoint(address);
    if (!ep || !ep->maxpacket)
        return;

    if (ep->trans_buf)
        usbd_ep_flush(address);
    usbd_ept_close(&core, address);
    ep->maxpacket = 0;
}

usbd_trans_status_t usbd_ep_write(uint8_t address, uint8_t *data, uint16_t length)
{
    static uint8_t padded[64];
    usb_ept_info *ep = endpoint(address);
    if (!usbd_is_configured() || !(address & 0x80) || !ep || !ep->maxpacket ||
        ep->stall || (!data && length) || length > ep->maxpacket)
        return USBD_TRANS_ERROR;
    if (ep->trans_buf)
        return USBD_TRANS_BUSY;

    /* The driver copies this packet to PMA synchronously. */
    if (length & 1)
    {
        memcpy(padded, data, length);
        data = padded;
    }
    usbd_ept_send(&core, address, length ? data : padded, length);
    return USBD_TRANS_OK;
}

usbd_trans_status_t usbd_ep_read(uint8_t address, uint8_t *data, uint16_t size)
{
    usb_ept_info *ep = endpoint(address);
    if (!usbd_is_configured() || (address & 0x80) || !ep || !data ||
        !size || size != ep->maxpacket || ep->stall)
        return USBD_TRANS_ERROR;
    if (ep->trans_buf)
        return USBD_TRANS_BUSY;

    usbd_ept_recv(&core, address, data, size);
    return USBD_TRANS_OK;
}

void usbd_ep_stall(uint8_t address)
{
    usb_ept_info *ep = endpoint(address);
    if (ep && ep->maxpacket)
        usbd_set_stall(&core, address);
}

void usbd_ep_clear_stall(uint8_t address)
{
    if (usbd_ep_is_stalled(address))
    {
        usbd_clear_stall(&core, address);
        restore_transfer(address);
    }
}

bool usbd_ep_is_stalled(uint8_t address)
{
    usb_ept_info *ep = endpoint(address);
    return ep && ep->maxpacket && ep->stall;
}

void usbd_ep_flush(uint8_t address)
{
    usb_ept_info *ep = endpoint(address);
    if (!ep || !ep->maxpacket)
        return;

    /* There is no flush call in this version of the AT library. */
    if (address & 0x80)
    {
        USB_SET_TXSTS(ep->eptn, (ep->stall ? USB_TX_STALL : USB_TX_NAK));
        USB_CLEAR_TXTC(ep->eptn);
    }
    else
    {
        USB_SET_RXSTS(ep->eptn, (ep->stall ? USB_RX_STALL : USB_RX_NAK));
        USB_CLEAR_RXTC(ep->eptn);
    }
    ep->trans_buf = NULL;
}

usbd_trans_status_t usbd_ctrl_write(uint8_t *data, uint16_t length)
{
    if (core.ept0_sts != USB_EPT0_SETUP || !(core.setup.bmRequestType & USB_REQ_DIR_DTH) ||
        !core.setup.wLength || !data || !length || length > sizeof(ep0_packet))
        return USBD_TRANS_ERROR;

    length = MIN(length, core.setup.wLength);
    memcpy(ep0_packet, data, length);
    usbd_ctrl_send(&core, ep0_packet, length);
    return USBD_TRANS_OK;
}

usbd_trans_status_t usbd_ctrl_read(uint8_t *data, uint16_t length)
{
    if (core.ept0_sts != USB_EPT0_SETUP || (core.setup.bmRequestType & USB_REQ_DIR_DTH) ||
        !data || !length || length != core.setup.wLength || length > sizeof(ep0_packet))
        return USBD_TRANS_ERROR;

    ep0_destination = data;
    usbd_ctrl_recv(&core, ep0_packet, length);
    return USBD_TRANS_OK;
}

void usbd_ctrl_stall(void)
{
    if (!core.class_handler)
        return;

    ep0_destination = NULL;
    core.ept0_sts = USB_EPT0_STALL;
    usbd_ctrl_unsupport(&core);
}

void usbd_gen_serial(char serial[12])
{
    const volatile uint32_t *uid = (const volatile uint32_t *)0x1FFFF7E8;
    const uint32_t words[] = { uid[0] + uid[2], uid[1] };
    for (unsigned i = 0; i < 12; ++i)
    {
        unsigned shift = 28 - 4 * (i % 8);
        serial[i] = "0123456789ABCDEF"[(words[i / 8] >> shift) & 15];
    }
}

void USBFS_L_CAN1_RX0_IRQHandler(void)
{
    usbd_irq_handler(&core);
}
