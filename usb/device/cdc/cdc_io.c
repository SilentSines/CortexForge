#include "hal.h"
#include "usb_device_conf.h"
#include "cdc_io.h"
#include "cdc_class.h"
#include "cdc_desc.h"

#ifdef USBD_USE_CDC

#define USBD_CDC_STDIO 1

#define TX_BUF_SIZE 1024
#define RX_BUF_SIZE 1024

typedef struct
{
    uint32_t head;
    uint32_t count;
} queue_t;

static struct
{
    struct
    {
        queue_t queue;
        uint8_t packet[CDC_PACKET] __attribute__((aligned(4)));
        uint8_t buf[TX_BUF_SIZE];
        volatile bool busy;
        bool need_zlp;
    } tx;

    struct
    {
        queue_t queue;
        uint8_t packet[2][CDC_PACKET] __attribute__((aligned(4)));
        uint8_t buf[RX_BUF_SIZE];
        volatile uint16_t length;
        volatile uint8_t index;
        volatile bool ready;
    } rx;

    volatile bool reset_pending;
} cdc;

#define QUEUE_ARGS(side) &(side).queue, (side).buf, sizeof((side).buf)

static uint32_t queue_pos(uint32_t head, uint32_t count, uint32_t capacity)
{
    uint32_t pos = head + count;
    return pos >= capacity ? pos - capacity : pos;
}

void cdc_reset(void)
{
    cdc.tx.busy = false;
    cdc.rx.ready = false;
    cdc.reset_pending = true;
}

static bool arm_rx(uint8_t index)
{
    if (usbd_ep_read(CDC_OUT, cdc.rx.packet[index], CDC_PACKET) != USBD_TRANS_OK)
        return false;

    cdc.rx.index = index;
    cdc.rx.ready = false;
    return true;
}

bool cdc_start_rx(void)
{
    return arm_rx(cdc.rx.index);
}

void cdc_in_done(uint8_t address)
{
    if (address == CDC_IN)
    {
        cdc.tx.busy = false;
    }
}

void cdc_out_done(uint8_t address, uint16_t length)
{
    if (address == CDC_OUT)
    {
        cdc.rx.length = (length <= CDC_PACKET) ? length : 0;
        cdc.rx.ready = true;
    }
}

static void sync_queues(void)
{
    if (!cdc.reset_pending)
    {
        return;
    }

    ISR_CRITICAL_SECTION(USBD_IRQN, cdc.reset_pending = false);
    cdc.tx.queue = (queue_t){0};
    cdc.rx.queue = (queue_t){0};
    cdc.tx.need_zlp = false;
}

static uint32_t append(queue_t *q, uint8_t *buf, uint32_t capacity,
                       const uint8_t *data, uint32_t size)
{
    uint32_t pos = queue_pos(q->head, q->count, capacity);
    size = MIN(size, capacity - q->count);
    uint32_t first = MIN(size, capacity - pos);
    memcpy(buf + pos, data, first);
    memcpy(buf, data + first, size - first);
    q->count += size;
    return size;
}

static void peek(const queue_t *q, const uint8_t *buf, uint32_t capacity,
                 uint8_t *data, uint32_t size)
{
    uint32_t first = MIN(size, capacity - q->head);
    memcpy(data, buf + q->head, first);
    memcpy(data + first, buf, size - first);
}

static void discard(queue_t *q, uint32_t capacity, uint32_t size)
{
    size = MIN(size, q->count);
    q->head = queue_pos(q->head, size, capacity);
    q->count -= size;
}

void cdc_monitor(void)
{
    sync_queues();
    if (!usbd_is_configured())
    {
        return;
    }

    bool receive = cdc.rx.ready && cdc.rx.length <= RX_BUF_SIZE - cdc.rx.queue.count;
    bool send = !cdc.tx.busy && (cdc.tx.queue.count || cdc.tx.need_zlp);
    if (!receive && !send)
    {
        return;
    }

    uint16_t n = (uint16_t)MIN(cdc.tx.queue.count, CDC_PACKET);
    if (send && n)
    {
        peek(QUEUE_ARGS(cdc.tx), cdc.tx.packet, n);
    }

    uint8_t index = cdc.rx.index;
    uint16_t length = cdc.rx.length;
    bool received = false;
    bool sent = false;
    ISR_CRITICAL_SECTION(USBD_IRQN,
        if (!cdc.reset_pending && usbd_is_configured())
        {
            received = receive && arm_rx(index ^ 1);
            sent = send && usbd_ep_write(CDC_IN, cdc.tx.packet, n) == USBD_TRANS_OK;
            if (sent)
                cdc.tx.busy = true;
        }
    );

    /* Keep the packet queued until the driver accepts the next transfer. */
    if (received && length)
        append(QUEUE_ARGS(cdc.rx), cdc.rx.packet[index], length);
    if (sent)
    {
        discard(&cdc.tx.queue, TX_BUF_SIZE, n);
        cdc.tx.need_zlp = n == CDC_PACKET && cdc.tx.queue.count == 0;
    }
}

void cdc_echo(void)
{
    uint8_t packet[CDC_PACKET];
    sync_queues();
    uint32_t space = TX_BUF_SIZE - cdc.tx.queue.count;
    uint32_t n = MIN(cdc.rx.queue.count, MIN(sizeof packet, space));
    if (n && usbd_is_configured())
    {
        peek(QUEUE_ARGS(cdc.rx), packet, n);
        append(QUEUE_ARGS(cdc.tx), packet, n);
        discard(&cdc.rx.queue, RX_BUF_SIZE, n);
    }
}

uint32_t cdc_write(const uint8_t *buf, uint32_t size)
{
    sync_queues();
    return buf && usbd_is_configured() ? append(QUEUE_ARGS(cdc.tx), buf, size) : 0;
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
    sync_queues();
    if (!buf)
    {
        return 0;
    }
    size = MIN(size, cdc.rx.queue.count);
    peek(QUEUE_ARGS(cdc.rx), buf, size);
    discard(&cdc.rx.queue, RX_BUF_SIZE, size);
    return size;
}

bool usbd_cdc_recv_byte(uint8_t *data)
{
    return usbd_cdc_recv(data, 1) == 1;
}

bool usbd_cdc_peek_rx(uint8_t *buf, uint32_t size)
{
    sync_queues();
    if (!buf || cdc.rx.queue.count < size)
    {
        return false;
    }
    peek(QUEUE_ARGS(cdc.rx), buf, size);
    return true;
}

void usbd_cdc_discard_rx(uint32_t size)
{
    sync_queues();
    discard(&cdc.rx.queue, RX_BUF_SIZE, size);
}

void usbd_cdc_clr_tx(void)
{
    sync_queues();
    cdc.tx.queue = (queue_t){0};
    cdc.tx.need_zlp = false;
}

void usbd_cdc_clr_rx(void)
{
    sync_queues();
    cdc.rx.queue = (queue_t){0};
    if (!cdc.rx.ready)
    {
        return;
    }

    ISR_CRITICAL_SECTION(USBD_IRQN,
        if (!cdc.reset_pending && cdc.rx.ready)
        {
            cdc.rx.length = 0;
            if (usbd_is_configured())
                cdc_start_rx();
        }
    );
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
