#include "usb_port.h"
#include "usb_device_conf.h"

#include "custom_hid_desc.h"
#include "custom_hid_class.h"

#ifdef USBD_USE_CUSTOM_HID

static uint8_t protocol;
static uint8_t idle_rate;

static void custom_hid_init(void)
{
    protocol = HID_PROTOCOL_REPORT;
    idle_rate = 0;
    custom_hid_reset();
}

static void custom_hid_bus_reset(uint8_t rhport)
{
    (void)rhport;
    custom_hid_init();
}

static bool custom_hid_deinit(void)
{
    custom_hid_reset();
    return true;
}

static uint16_t custom_hid_open(uint8_t rhport, const tusb_desc_interface_t *itf, uint16_t max_len)
{
    const uint16_t length = TUD_HID_INOUT_DESC_LEN;
    if (max_len < length || itf->bInterfaceNumber != CUSTOM_HID_IF_NUM ||
        itf->bInterfaceClass != TUSB_CLASS_HID || itf->bNumEndpoints != 2)
    {
        return 0;
    }

    const uint8_t *hid = tu_desc_next(itf);
    if (tu_desc_type(hid) != HID_DESC_TYPE_HID || tu_desc_len(hid) != sizeof(tusb_hid_descriptor_hid_t))
    {
        return 0;
    }

    uint8_t out = 0, in = 0;
    if (!usbd_open_edpt_pair(rhport, tu_desc_next(hid), itf->bNumEndpoints,
                             TUSB_XFER_INTERRUPT, &out, &in) ||
        out != CUSTOM_HID_OUT || in != CUSTOM_HID_IN)
    {
        return 0;
    }

    custom_hid_init();
    return custom_hid_start_rx() ? length : 0;
}

static bool custom_hid_control(uint8_t rhport, uint8_t stage, const tusb_control_request_t *request)
{
    if (stage != CONTROL_STAGE_SETUP)
    {
        return true;
    }

    if (request->bmRequestType_bit.recipient != TUSB_REQ_RCPT_INTERFACE ||
        request->wIndex != CUSTOM_HID_IF_NUM)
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

        if (request->bRequest == TUSB_REQ_GET_DESCRIPTOR &&
            tu_u16_low(request->wValue) == 0)
        {
            uint16_t length;
            const uint8_t *desc = custom_hid_descriptor(tu_u16_high(request->wValue), &length);
            return desc && tud_control_xfer(rhport, request, (void *)desc, length);
        }
        return false;
    }

    if (request->bmRequestType_bit.type != TUSB_REQ_TYPE_CLASS)
    {
        return false;
    }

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

static bool custom_hid_xfer(uint8_t rhport, uint8_t address, xfer_result_t result, uint32_t length)
{
    (void)rhport;
    if (address == CUSTOM_HID_OUT && result == XFER_RESULT_SUCCESS)
    {
        custom_hid_out_done(length);
    }
    return result == XFER_RESULT_SUCCESS;
}

const usbd_class_driver_t custom_hid_class_handler =
{
    .name = "Custom HID",
    .init = custom_hid_init,
    .deinit = custom_hid_deinit,
    .reset = custom_hid_bus_reset,
    .open = custom_hid_open,
    .control_xfer_cb = custom_hid_control,
    .xfer_cb = custom_hid_xfer
};

#endif
