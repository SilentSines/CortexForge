#include "usb_port.h"
#include "usb_device_conf.h"

#include "cdc_desc.h"
#include "cdc_class.h"

#ifdef USBD_USE_CDC

static cdc_line_coding_t line_coding =
{
    .bit_rate = 115200,
    .stop_bits = CDC_LINE_CODING_STOP_BITS_1,
    .parity = CDC_LINE_CODING_PARITY_NONE,
    .data_bits = 8
};
static cdc_line_coding_t pending_coding;

static void cdc_bus_reset(uint8_t rhport)
{
    (void)rhport;
    cdc_reset();
}

static bool cdc_deinit(void)
{
    cdc_reset();
    return true;
}

static uint16_t cdc_open(uint8_t rhport, const tusb_desc_interface_t *itf, uint16_t max_len)
{
    /* TinyUSB has already consumed the configuration header and IAD. */
    const uint16_t length = CDC_INTERFACE_LEN;
    if (max_len < length || itf->bInterfaceNumber != CDC_CTRL_IF_NUM ||
        itf->bInterfaceClass != TUSB_CLASS_CDC || itf->bInterfaceSubClass != CDC_COMM_SUBCLASS_ABSTRACT_CONTROL_MODEL)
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

    cdc_reset();
    return cdc_start_rx() ? length : 0;
}

static bool cdc_control(uint8_t rhport, uint8_t stage, const tusb_control_request_t *request)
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
        request->wIndex > CDC_DATA_IF_NUM)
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
        return false;
    }

    if (request->bmRequestType_bit.type != TUSB_REQ_TYPE_CLASS || request->wIndex != CDC_CTRL_IF_NUM)
    {
        return false;
    }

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

static bool cdc_xfer(uint8_t rhport, uint8_t address, xfer_result_t result, uint32_t length)
{
    (void)rhport;
    if (address == CDC_OUT)
    {
        cdc_out_done(result == XFER_RESULT_SUCCESS && length <= CDC_PACKET ? (uint16_t)length : 0);
    }
    return result == XFER_RESULT_SUCCESS;
}

const usbd_class_driver_t cdc_class_handler =
{
    .name = "CDC",
    .init = cdc_reset,
    .deinit = cdc_deinit,
    .reset = cdc_bus_reset,
    .open = cdc_open,
    .control_xfer_cb = cdc_control,
    .xfer_cb = cdc_xfer
};

#endif
