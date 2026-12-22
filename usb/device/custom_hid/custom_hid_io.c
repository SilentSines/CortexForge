#include "usb_port.h"
#include "usb_device_conf.h"

#include "custom_hid_io.h"
#include "custom_hid_class.h"
#include "custom_hid_desc.h"

#ifdef USBD_USE_CUSTOM_HID

#include "common/tusb_fifo.h"

#define TX_BUF_SIZE 2048
#define RX_BUF_SIZE 2048
#define PAYLOAD_SIZE (CUSTOM_HID_PACKET - 1)

static uint8_t tx_buf[TX_BUF_SIZE];
static uint8_t rx_buf[RX_BUF_SIZE];
static tu_fifo_t tx = TU_FIFO_INIT(tx_buf, TX_BUF_SIZE, false);
static tu_fifo_t rx = TU_FIFO_INIT(rx_buf, RX_BUF_SIZE, false);

static uint8_t tx_packet[CUSTOM_HID_PACKET] __attribute__((aligned(4)));
static uint8_t rx_packet[CUSTOM_HID_PACKET] __attribute__((aligned(4)));

void custom_hid_reset(void)
{
    tu_fifo_clear(&tx);
    tu_fifo_clear(&rx);
}

bool custom_hid_start_rx(void)
{
    /* Reserve space for a complete payload before accepting another report. */
    return tu_fifo_remaining(&rx) >= PAYLOAD_SIZE &&
           usbd_edpt_ready(TUD_OPT_RHPORT, CUSTOM_HID_OUT) &&
           usbd_edpt_xfer(TUD_OPT_RHPORT, CUSTOM_HID_OUT, rx_packet, sizeof(rx_packet), false);
}

void custom_hid_out_done(uint32_t length)
{
    if (length == 0 || length > sizeof(rx_packet))
        return;

    uint8_t size = rx_packet[0];
    if (size && size < length)
        tu_fifo_write_n(&rx, rx_packet + 1, size);
}

void custom_hid_monitor(void)
{
    if (!tud_ready())
        return;

    custom_hid_start_rx();

    if (tu_fifo_empty(&tx) || !usbd_edpt_ready(TUD_OPT_RHPORT, CUSTOM_HID_IN))
        return;

    /* Keep the in-flight report stable even if the application clears the queue. */
    tu_fifo_peek_n(&tx, tx_packet, sizeof(tx_packet));
    if (usbd_edpt_xfer(TUD_OPT_RHPORT, CUSTOM_HID_IN, tx_packet, sizeof(tx_packet), false))
        tu_fifo_advance_read_pointer(&tx, sizeof(tx_packet));
}

void usbd_custom_hid_send(const uint8_t *buf, uint32_t size)
{
    if ((!buf && size) || !tud_mounted() || tu_fifo_remaining(&tx) < CUSTOM_HID_PACKET)
        return;

    uint8_t packet[CUSTOM_HID_PACKET] = {0};
    packet[0] = (uint8_t)tu_min32(size, PAYLOAD_SIZE);
    if (packet[0])
        memcpy(packet + 1, buf, packet[0]);
    tu_fifo_write_n(&tx, packet, sizeof(packet));
}

void usbd_custom_hid_send_byte(uint8_t data)
{
    usbd_custom_hid_send(&data, 1);
}

uint32_t usbd_custom_hid_recv(uint8_t *buf, uint32_t size)
{
    if (!buf)
        return 0;

    return tu_fifo_read_n(&rx, buf, (uint16_t)tu_min32(size, tu_fifo_count(&rx)));
}

bool usbd_custom_hid_recv_byte(uint8_t *data)
{
    return data && tu_fifo_read(&rx, data);
}

bool usbd_custom_hid_peek_rx(uint8_t *buf, uint32_t size)
{
    if (!buf || size > tu_fifo_count(&rx))
        return false;

    return tu_fifo_peek_n(&rx, buf, (uint16_t)size) == size;
}

void usbd_custom_hid_discard_rx(uint32_t size)
{
    tu_fifo_advance_read_pointer(&rx, (uint16_t)tu_min32(size, tu_fifo_count(&rx)));
}

void usbd_custom_hid_clr_tx(void)
{
    tu_fifo_clear(&tx);
}

void usbd_custom_hid_clr_rx(void)
{
    tu_fifo_clear(&rx);
}

bool usbd_custom_hid_empty(void)
{
    return tu_fifo_empty(&tx);
}

bool usbd_custom_hid_available(void)
{
    return !tu_fifo_empty(&rx);
}

#endif
