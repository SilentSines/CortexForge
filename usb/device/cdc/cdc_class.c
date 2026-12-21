#include "hal.h"
#include "usb_device_conf.h"
#include "cdc_desc.h"
#include "cdc_class.h"

#ifdef USBD_USE_CDC

/* dwDTERate (little endian), stop bits, parity, data bits. */
static uint8_t line_coding[CDC_LINE_CODING_SIZE] = {0x00, 0xC2, 0x01, 0x00, 0, 0, 8};
static uint8_t pending_coding[CDC_LINE_CODING_SIZE];

static void cdc_clear(void)
{
    cdc_reset();
    usbd_ep_close(CDC_CMD);
    usbd_ep_close(CDC_IN);
    usbd_ep_close(CDC_OUT);
}

static void cdc_configure(void)
{
    cdc_reset();
    if (usbd_ep_open(CDC_CMD, TRANS_EP_TYPE_INTERRUPT, 8) != USBD_TRANS_OK ||
        usbd_ep_open(CDC_IN, TRANS_EP_TYPE_BULK, CDC_PACKET) != USBD_TRANS_OK ||
        usbd_ep_open(CDC_OUT, TRANS_EP_TYPE_BULK, CDC_PACKET) != USBD_TRANS_OK ||
        !cdc_start_rx())
    {
        cdc_clear();
        usbd_ctrl_stall();
    }
}

static bool cdc_setup(const usbd_setup_pkt_t *request)
{
    /* Both USB stacks forward interface requests. CDC only uses alternate setting zero. */
    static uint8_t zero[2];
    if (!request || request->index > CDC_DATA_IF_NUM)
        return false;

    if (request->type == 0x81 && request->value == 0)
    {
        if (request->request == CDC_REQ_GET_STATUS && request->length == 2)
            return usbd_ctrl_write(zero, 2) == USBD_TRANS_OK;
        if (request->request == CDC_REQ_GET_INTERFACE && request->length == 1)
            return usbd_ctrl_write(zero, 1) == USBD_TRANS_OK;
    }
    if (request->type == 0x01 && request->request == CDC_REQ_SET_INTERFACE)
        return request->value == 0 && request->length == 0;

    if (request->index != CDC_CTRL_IF_NUM)
        return false;

    switch (request->request)
    {
        case CDC_REQ_GET_LINE_CODING:
            return request->type == 0xA1 && request->value == 0 &&
                   request->length == CDC_LINE_CODING_SIZE &&
                   usbd_ctrl_write(line_coding, sizeof(line_coding)) == USBD_TRANS_OK;

        case CDC_REQ_SET_LINE_CODING:
            return request->type == 0x21 && request->value == 0 &&
                   request->length == CDC_LINE_CODING_SIZE &&
                   usbd_ctrl_read(pending_coding, sizeof(pending_coding)) == USBD_TRANS_OK;

        case CDC_REQ_SET_CONTROL_LINE_STATE:
        case CDC_REQ_SEND_BREAK:
            return request->type == 0x21 && request->length == 0;

        default:
            return false;
    }
}

static void cdc_control_out(uint16_t length)
{
    if (length == CDC_LINE_CODING_SIZE)
        memcpy(line_coding, pending_coding, length);
    else
        usbd_ctrl_stall();
}

const usbd_class_ops_t cdc_class_handler =
{
    .configure = cdc_configure,
    .reset = cdc_clear,
    .setup = cdc_setup,
    .control_out = cdc_control_out,
    .data_in = cdc_in_done,
    .data_out = cdc_out_done
};

#endif
