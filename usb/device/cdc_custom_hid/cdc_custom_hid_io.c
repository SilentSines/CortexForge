#include "usb_port.h"
#include "usb_device_conf.h"

#include "cdc_custom_hid_io.h"
#include "cdc_custom_hid_class.h"
#include "cdc_custom_hid_desc.h"

#ifdef USBD_USE_CDC_CUSTOM_HID

#include "common/tusb_fifo.h"

#define USBD_CDC_STDIO 1

#define CDC_TX_BUF_SIZE 1024
#define CDC_RX_BUF_SIZE 1024
#define HID_TX_BUF_SIZE 2048
#define HID_RX_BUF_SIZE 2048
#define HID_PAYLOAD_SIZE (CUSTOM_HID_PACKET - 1)

static uint8_t cdc_tx_buf[CDC_TX_BUF_SIZE];
static uint8_t cdc_rx_buf[CDC_RX_BUF_SIZE];
static tu_fifo_t cdc_tx = TU_FIFO_INIT(cdc_tx_buf, CDC_TX_BUF_SIZE, false);
static tu_fifo_t cdc_rx = TU_FIFO_INIT(cdc_rx_buf, CDC_RX_BUF_SIZE, false);

static uint8_t hid_tx_buf[HID_TX_BUF_SIZE];
static uint8_t hid_rx_buf[HID_RX_BUF_SIZE];
static tu_fifo_t hid_tx = TU_FIFO_INIT(hid_tx_buf, HID_TX_BUF_SIZE, false);
static tu_fifo_t hid_rx = TU_FIFO_INIT(hid_rx_buf, HID_RX_BUF_SIZE, false);

static uint8_t cdc_tx_packet[CDC_PACKET] __attribute__((aligned(4)));
static uint8_t cdc_rx_packet[CDC_PACKET] __attribute__((aligned(4)));
static uint8_t hid_tx_packet[CUSTOM_HID_PACKET] __attribute__((aligned(4)));
static uint8_t hid_rx_packet[CUSTOM_HID_PACKET] __attribute__((aligned(4)));
static bool need_zlp;

void cdc_custom_hid_reset(void)
{
    tu_fifo_clear(&cdc_tx);
    tu_fifo_clear(&cdc_rx);
    tu_fifo_clear(&hid_tx);
    tu_fifo_clear(&hid_rx);
    need_zlp = false;
}

bool cdc_custom_hid_start_rx(uint8_t address)
{
    switch (address)
    {
        case CDC_OUT :          return tu_fifo_remaining(&cdc_rx) >= CDC_PACKET &&
                                       usbd_edpt_ready(TUD_OPT_RHPORT, address) &&
                                       usbd_edpt_xfer(TUD_OPT_RHPORT, address, cdc_rx_packet, CDC_PACKET, false);

        case CUSTOM_HID_OUT :   return tu_fifo_remaining(&hid_rx) >= HID_PAYLOAD_SIZE &&
                                       usbd_edpt_ready(TUD_OPT_RHPORT, address) &&
                                       usbd_edpt_xfer(TUD_OPT_RHPORT, address, hid_rx_packet, CUSTOM_HID_PACKET, false);

        default :   return false;
    }
}

void cdc_custom_hid_out_done(uint8_t address, uint32_t length)
{
    if (address == CDC_OUT && length <= CDC_PACKET)
    {
        tu_fifo_write_n(&cdc_rx, cdc_rx_packet, (uint16_t)length);
    }
    else if (address == CUSTOM_HID_OUT && length <= CUSTOM_HID_PACKET)
    {
        uint8_t size = hid_rx_packet[0];
        if (size && size < length)
        {
            tu_fifo_write_n(&hid_rx, hid_rx_packet + 1, size);
        }
    }
}

static void cdc_monitor(void)
{
    cdc_custom_hid_start_rx(CDC_OUT);

    if ((tu_fifo_empty(&cdc_tx) && !need_zlp) || !usbd_edpt_ready(TUD_OPT_RHPORT, CDC_IN))
    {
        return;
    }

    uint16_t length = tu_fifo_peek_n(&cdc_tx, cdc_tx_packet, CDC_PACKET);
    if (usbd_edpt_xfer(TUD_OPT_RHPORT, CDC_IN, cdc_tx_packet, length, false))
    {
        tu_fifo_advance_read_pointer(&cdc_tx, length);
        need_zlp = length == CDC_PACKET && tu_fifo_empty(&cdc_tx);
    }
}

static void custom_hid_monitor(void)
{
    cdc_custom_hid_start_rx(CUSTOM_HID_OUT);

    if (tu_fifo_empty(&hid_tx) || !usbd_edpt_ready(TUD_OPT_RHPORT, CUSTOM_HID_IN))
    {
        return;
    }

    tu_fifo_peek_n(&hid_tx, hid_tx_packet, CUSTOM_HID_PACKET);
    if (usbd_edpt_xfer(TUD_OPT_RHPORT, CUSTOM_HID_IN, hid_tx_packet, CUSTOM_HID_PACKET, false))
    {
        tu_fifo_advance_read_pointer(&hid_tx, CUSTOM_HID_PACKET);
    }
}

void cdc_custom_hid_monitor(void)
{
    if (tud_ready())
    {
        cdc_monitor();
        custom_hid_monitor();
    }
}

/* CDC */
static uint32_t cdc_write(const uint8_t *buf, uint32_t size)
{
    if (!buf || !tud_mounted())
    {
        return 0;
    }

    return tu_fifo_write_n(&cdc_tx, buf, (uint16_t)tu_min32(size, tu_fifo_remaining(&cdc_tx)));
}

void usbd_cdc_send(const uint8_t *buf, uint32_t size)
{
    cdc_write(buf, size);
}

void usbd_cdc_send_byte(uint8_t data)
{
    cdc_write(&data, 1);
}

uint32_t usbd_cdc_recv(uint8_t *buf, uint32_t size)
{
    if (!buf)
    {
        return 0;
    }

    return tu_fifo_read_n(&cdc_rx, buf, (uint16_t)tu_min32(size, tu_fifo_count(&cdc_rx)));
}

bool usbd_cdc_recv_byte(uint8_t *data)
{
    return data && tu_fifo_read(&cdc_rx, data);
}

bool usbd_cdc_peek_rx(uint8_t *buf, uint32_t size)
{
    if (!buf || size > tu_fifo_count(&cdc_rx))
    {
        return false;
    }

    return tu_fifo_peek_n(&cdc_rx, buf, (uint16_t)size) == size;
}

void usbd_cdc_discard_rx(uint32_t size)
{
    tu_fifo_advance_read_pointer(&cdc_rx, (uint16_t)tu_min32(size, tu_fifo_count(&cdc_rx)));
}

void usbd_cdc_clr_tx(void)
{
    tu_fifo_clear(&cdc_tx);
    need_zlp = false;
}

void usbd_cdc_clr_rx(void)
{
    tu_fifo_clear(&cdc_rx);
    if (tud_ready())
    {
        cdc_custom_hid_start_rx(CDC_OUT);
    }
}

/* Custom HID */
void usbd_custom_hid_send(const uint8_t *buf, uint32_t size)
{
    if ((!buf && size) || !tud_mounted() || tu_fifo_remaining(&hid_tx) < CUSTOM_HID_PACKET)
    {
        return;
    }

    uint8_t packet[CUSTOM_HID_PACKET] = {0};
    packet[0] = (uint8_t)tu_min32(size, HID_PAYLOAD_SIZE);
    if (packet[0])
    {
        memcpy(packet + 1, buf, packet[0]);
    }
    tu_fifo_write_n(&hid_tx, packet, sizeof(packet));
}

void usbd_custom_hid_send_byte(uint8_t data)
{
    usbd_custom_hid_send(&data, 1);
}

uint32_t usbd_custom_hid_recv(uint8_t *buf, uint32_t size)
{
    if (!buf)
    {
        return 0;
    }

    return tu_fifo_read_n(&hid_rx, buf, (uint16_t)tu_min32(size, tu_fifo_count(&hid_rx)));
}

bool usbd_custom_hid_recv_byte(uint8_t *data)
{
    return data && tu_fifo_read(&hid_rx, data);
}

bool usbd_custom_hid_peek_rx(uint8_t *buf, uint32_t size)
{
    if (!buf || size > tu_fifo_count(&hid_rx))
    {
        return false;
    }

    return tu_fifo_peek_n(&hid_rx, buf, (uint16_t)size) == size;
}

void usbd_custom_hid_discard_rx(uint32_t size)
{
    tu_fifo_advance_read_pointer(&hid_rx, (uint16_t)tu_min32(size, tu_fifo_count(&hid_rx)));
}

void usbd_custom_hid_clr_tx(void)
{
    tu_fifo_clear(&hid_tx);
}

void usbd_custom_hid_clr_rx(void)
{
    tu_fifo_clear(&hid_rx);
}

bool usbd_custom_hid_empty(void)
{
    return tu_fifo_empty(&hid_tx);
}

bool usbd_custom_hid_available(void)
{
    return !tu_fifo_empty(&hid_rx);
}

#if USBD_CDC_STDIO
#include <stdio.h>

#ifdef ARM
int fputc(int ch, FILE *stream)
{
    (void)stream;
    uint8_t byte = (uint8_t)ch;
    return cdc_write(&byte, 1) ? byte : EOF;
}

int fgetc(FILE *stream)
{
    (void)stream;
    uint8_t byte;
    return usbd_cdc_recv_byte(&byte) ? byte : EOF;
}
#endif
#ifdef GCC
int _write(int file, char *ptr, int len)
{
    (void)file;
    return len > 0 ? (int)cdc_write((const uint8_t *)ptr, (uint32_t)len) : 0;
}

int _read(int file, char *ptr, int len)
{
    (void)file;
    return len > 0 ? (int)usbd_cdc_recv((uint8_t *)ptr, (uint32_t)len) : 0;
}
#endif
#endif
#endif
