#include "usb_port.h"
#include "usb_device_conf.h"

#include "cdc_custom_hid_desc.h"
#include "cdc_custom_hid_class.h"

#ifdef USBD_USE_CDC_CUSTOM_HID

static cdc_line_coding_t line_coding =
{
    .bit_rate = 115200,
    .stop_bits = CDC_LINE_CODING_STOP_BITS_1,
    .parity = CDC_LINE_CODING_PARITY_NONE,
    .data_bits = 8
};
static cdc_line_coding_t pending_coding;
static uint8_t protocol;
static uint8_t idle_rate;

static void cdc_custom_hid_init(void)
{
    protocol = HID_PROTOCOL_REPORT;
    idle_rate = 0;
    cdc_custom_hid_reset();
}

static void cdc_custom_hid_bus_reset(uint8_t rhport)
{
    (void)rhport;
    cdc_custom_hid_init();
}

static bool cdc_custom_hid_deinit(void)
{
    cdc_custom_hid_reset();
    return true;
}

/* TinyUSB calls open once per function. The CDC block includes both CDC interfaces. */
static uint16_t cdc_custom_hid_open(uint8_t rhport, const tusb_desc_interface_t *itf, uint16_t max_len)
{
    uint16_t length;
    uint8_t out;
    if (itf->bInterfaceNumber == CDC_CTRL_IF_NUM && itf->bInterfaceClass == TUSB_CLASS_CDC &&
        itf->bInterfaceSubClass == CDC_COMM_SUBCLASS_ABSTRACT_CONTROL_MODEL)
    {
        length = CDC_INTERFACE_LEN;
        out = CDC_OUT;
    }
    else if (itf->bInterfaceNumber == CUSTOM_HID_IF_NUM && itf->bInterfaceClass == TUSB_CLASS_HID)
    {
        length = TUD_HID_INOUT_DESC_LEN;
        out = CUSTOM_HID_OUT;
    }
    else
    {
        return 0;
    }

    if (max_len < length)
    {
        return 0;
    }

    const uint8_t *desc = (const uint8_t *)itf;
    const uint8_t *end = desc + length;
    while (desc < end)
    {
        if (desc[0] < 2 || desc[0] > end - desc)
        {
            return 0;
        }
        if (tu_desc_type(desc) == TUSB_DESC_ENDPOINT)
        {
            if (desc[0] != sizeof(tusb_desc_endpoint_t) || !usbd_edpt_open(rhport, (const tusb_desc_endpoint_t *)desc))
            {
                return 0;
            }
        }
        desc = tu_desc_next(desc);
    }

    return cdc_custom_hid_start_rx(out) ? length : 0;
}

static bool cdc_control(uint8_t rhport, const tusb_control_request_t *request)
{
    const bool in = request->bmRequestType_bit.direction == TUSB_DIR_IN;
    switch (request->bRequest)
    {
        case CDC_REQUEST_GET_LINE_CODING :  return in && request->wValue == 0 && request->wLength == sizeof(line_coding) &&
                                                   tud_control_xfer(rhport, request, &line_coding, sizeof(line_coding));

        case CDC_REQUEST_SET_LINE_CODING :  if (in || request->wValue != 0 || request->wLength != sizeof(pending_coding))
                                            {
                                                return false;
                                            }
                                            pending_coding = line_coding;
                                            return tud_control_xfer(rhport, request, &pending_coding, sizeof(pending_coding));

        case CDC_REQUEST_SET_CONTROL_LINE_STATE :
        case CDC_REQUEST_SEND_BREAK :               return !in && request->wLength == 0 &&
                                                           tud_control_status(rhport, request);

        default :   return false;
    }
}

static bool custom_hid_control(uint8_t rhport, const tusb_control_request_t *request)
{
    /* Only interrupt OUT carries the private data stream. */
    static uint8_t get_report[CUSTOM_HID_PACKET];
    static uint8_t set_report[CUSTOM_HID_PACKET];
    const bool in = request->bmRequestType_bit.direction == TUSB_DIR_IN;
    switch (request->bRequest)
    {
        case HID_REQ_CONTROL_GET_REPORT :   return in && request->wLength &&
                                                   tud_control_xfer(rhport, request, get_report, sizeof(get_report));

        case HID_REQ_CONTROL_SET_REPORT :   return !in && request->wLength &&
                                                   request->wLength <= sizeof(set_report) &&
                                                   tud_control_xfer(rhport, request, set_report, request->wLength);

        case HID_REQ_CONTROL_GET_IDLE :     return in && request->wLength == 1 &&
                                                   tud_control_xfer(rhport, request, &idle_rate, 1);

        case HID_REQ_CONTROL_SET_IDLE :     if (in || request->wLength)
                                            {
                                                return false;
                                            }
                                            idle_rate = tu_u16_high(request->wValue);
                                            return tud_control_status(rhport, request);

        case HID_REQ_CONTROL_GET_PROTOCOL : return in && request->wLength == 1 &&
                                                   tud_control_xfer(rhport, request, &protocol, 1);

        case HID_REQ_CONTROL_SET_PROTOCOL : if (in || request->wLength || request->wValue > HID_PROTOCOL_REPORT)
                                            {
                                                return false;
                                            }
                                            protocol = tu_u16_low(request->wValue);
                                            return tud_control_status(rhport, request);

        default :   return false;
    }
}

static bool cdc_custom_hid_control(uint8_t rhport, uint8_t stage, const tusb_control_request_t *request)
{
    if (stage != CONTROL_STAGE_SETUP)
    {
        if (stage == CONTROL_STAGE_DATA && request->wIndex == CDC_CTRL_IF_NUM &&
            request->bRequest == CDC_REQUEST_SET_LINE_CODING)
        {
            line_coding = pending_coding;
        }
        return true;
    }

    if (request->bmRequestType_bit.recipient != TUSB_REQ_RCPT_INTERFACE ||
        request->wIndex > CUSTOM_HID_IF_NUM)
    {
        return false;
    }

    /* TinyUSB handles GET_INTERFACE and SET_INTERFACE for alternate setting zero. */
    if (request->bmRequestType_bit.type == TUSB_REQ_TYPE_STANDARD &&
        request->bmRequestType_bit.direction == TUSB_DIR_IN)
    {
        static uint16_t status;
        if (request->bRequest == TUSB_REQ_GET_STATUS && request->wValue == 0 && request->wLength == sizeof(status))
        {
            return tud_control_xfer(rhport, request, &status, sizeof(status));
        }

        if (request->wIndex == CUSTOM_HID_IF_NUM && request->bRequest == TUSB_REQ_GET_DESCRIPTOR &&
            tu_u16_low(request->wValue) == 0)
        {
            uint16_t length;
            const uint8_t *desc = cdc_custom_hid_descriptor(tu_u16_high(request->wValue), &length);
            return desc && tud_control_xfer(rhport, request, (void *)desc, length);
        }
        return false;
    }

    if (request->bmRequestType_bit.type != TUSB_REQ_TYPE_CLASS)
    {
        return false;
    }

    switch (request->wIndex)
    {
        case CDC_CTRL_IF_NUM :      return cdc_control(rhport, request);
        case CUSTOM_HID_IF_NUM :    return custom_hid_control(rhport, request);
        default :                   return false;
    }
}

static bool cdc_custom_hid_xfer(uint8_t rhport, uint8_t address, xfer_result_t result, uint32_t length)
{
    (void)rhport;
    if (result != XFER_RESULT_SUCCESS)
    {
        return false;
    }

    if (tu_edpt_dir(address) == TUSB_DIR_OUT && length)
    {
        cdc_custom_hid_out_done(address, length);
    }
    return true;
}

const usbd_class_driver_t cdc_custom_hid_class_handler =
{
    .name = "CDC + Custom HID",
    .init = cdc_custom_hid_init,
    .deinit = cdc_custom_hid_deinit,
    .reset = cdc_custom_hid_bus_reset,
    .open = cdc_custom_hid_open,
    .control_xfer_cb = cdc_custom_hid_control,
    .xfer_cb = cdc_custom_hid_xfer
};

#endif
