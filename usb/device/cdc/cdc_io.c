#include "usb_port.h"
#include "usb_device_conf.h"

#include "cdc_io.h"
#include "cdc_class.h"
#include "cdc_desc.h"

#ifdef USBD_USE_CDC

#include "common/tusb_fifo.h"

#define USBD_CDC_STDIO 1

#define TX_BUF_SIZE 1024
#define RX_BUF_SIZE 1024

static uint8_t tx_buf[TX_BUF_SIZE];
static uint8_t rx_buf[RX_BUF_SIZE];
static tu_fifo_t tx = TU_FIFO_INIT(tx_buf, TX_BUF_SIZE, false);
static tu_fifo_t rx = TU_FIFO_INIT(rx_buf, RX_BUF_SIZE, false);

static uint8_t tx_packet[CDC_PACKET] __attribute__((aligned(4)));
static uint8_t rx_packet[CDC_PACKET] __attribute__((aligned(4)));
static bool need_zlp;

void cdc_reset(void)
{
    tu_fifo_clear(&tx);
    tu_fifo_clear(&rx);
    need_zlp = false;
}

bool cdc_start_rx(void)
{
    return tu_fifo_remaining(&rx) >= CDC_PACKET &&
           usbd_edpt_ready(TUD_OPT_RHPORT, CDC_OUT) &&
           usbd_edpt_xfer(TUD_OPT_RHPORT, CDC_OUT, rx_packet, CDC_PACKET, false);
}

void cdc_out_done(uint16_t length)
{
    if (length)
    {
        tu_fifo_write_n(&rx, rx_packet, length);
    }
}

void cdc_monitor(void)
{
    if (!tud_ready())
    {
        return;
    }

    cdc_start_rx();

    if ((tu_fifo_empty(&tx) && !need_zlp) || !usbd_edpt_ready(TUD_OPT_RHPORT, CDC_IN))
    {
        return;
    }

    uint16_t length = tu_fifo_peek_n(&tx, tx_packet, CDC_PACKET);
    if (usbd_edpt_xfer(TUD_OPT_RHPORT, CDC_IN, tx_packet, length, false))
    {
        tu_fifo_advance_read_pointer(&tx, length);
        need_zlp = length == CDC_PACKET && tu_fifo_empty(&tx);
    }
}

static uint32_t cdc_write(const uint8_t *buf, uint32_t size)
{
    if (!buf || !tud_mounted())
    {
        return 0;
    }

    return tu_fifo_write_n(&tx, buf, (uint16_t)tu_min32(size, tu_fifo_remaining(&tx)));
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

    return tu_fifo_read_n(&rx, buf, (uint16_t)tu_min32(size, tu_fifo_count(&rx)));
}

bool usbd_cdc_recv_byte(uint8_t *data)
{
    return data && tu_fifo_read(&rx, data);
}

bool usbd_cdc_peek_rx(uint8_t *buf, uint32_t size)
{
    if (!buf || size > tu_fifo_count(&rx))
    {
        return false;
    }

    return tu_fifo_peek_n(&rx, buf, (uint16_t)size) == size;
}

void usbd_cdc_discard_rx(uint32_t size)
{
    tu_fifo_advance_read_pointer(&rx, (uint16_t)tu_min32(size, tu_fifo_count(&rx)));
}

void usbd_cdc_clr_tx(void)
{
    tu_fifo_clear(&tx);
    need_zlp = false;
}

void usbd_cdc_clr_rx(void)
{
    tu_fifo_clear(&rx);
    if (tud_ready())
    {
        cdc_start_rx();
    }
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
