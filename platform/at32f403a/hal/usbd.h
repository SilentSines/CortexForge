#ifndef USBD_H
#define USBD_H

#include <stdbool.h>
#include <stdint.h>

#define USBD_VENDOR_ID   0x2E3C

#define USBD_IRQN USBFS_L_CAN1_RX0_IRQn

typedef enum
{
    TRANS_EP_TYPE_CONTROL = 0,
    TRANS_EP_TYPE_ISO,
    TRANS_EP_TYPE_BULK,
    TRANS_EP_TYPE_INTERRUPT
} trans_ep_type_t;

typedef enum
{
    USBD_SPEED_TYPE_LOW = 0,
    USBD_SPEED_TYPE_FULL,
    USBD_SPEED_TYPE_HIGH
} usbd_speed_t;

typedef enum
{
    USBD_TRANS_OK = 0,
    USBD_TRANS_BUSY,
    USBD_TRANS_ERROR
} usbd_trans_status_t;

typedef struct
{
    uint8_t type;
    uint8_t request;
    uint16_t value;
    uint16_t index;
    uint16_t length;
} usbd_setup_pkt_t;

typedef struct
{
    void (*configure)(void);
    void (*reset)(void);
    bool (*setup)(const usbd_setup_pkt_t *request); /* Return false to stall EP0. */
    void (*control_in)(void); /* Optional, for class control IN transfers. */
    void (*control_out)(uint16_t length);
    void (*data_in)(uint8_t address);
    void (*data_out)(uint8_t address, uint16_t length);
    /* Optional bus and isochronous events. */
    void (*suspend)(void);
    void (*resume)(void);
    void (*sof)(void);
    void (*iso_incomplete_in)(uint8_t address);
    void (*iso_incomplete_out)(uint8_t address);
} usbd_class_ops_t;

typedef struct
{
    const uint8_t *device;
    uint16_t device_size;
    const uint8_t *config;
    uint16_t config_size;
    const uint8_t *(*string)(uint8_t index);

    /* Reserved for other ports. These full-speed drivers ignore them. */
    const uint8_t *hs_config;
    uint16_t hs_config_size;
    const uint8_t *qualifier;
    uint16_t qualifier_size;
    const uint8_t *bos;
    uint16_t bos_size;
} usbd_desc_table_t;

void usbd_bus_init(const usbd_class_ops_t *ops, const usbd_desc_table_t *descriptors);
void usbd_bus_deinit(void);
bool usbd_is_configured(void);
bool usbd_is_suspended(void);
usbd_speed_t usbd_get_speed(void);
void usbd_bus_connect(void);
void usbd_bus_disconnect(void);
/* Reserved. These ports return USBD_TRANS_ERROR for remote wakeup. */
usbd_trans_status_t usbd_bus_remote_wakeup(void);

/* Bulk and interrupt endpoints. Submit one packet at a time.
 * Read into a full packet buffer. A zero-length write sends a ZLP.
 * Keep buffers valid until completion, flush, close or reset. */
usbd_trans_status_t usbd_ep_open(uint8_t address, trans_ep_type_t type, uint16_t size);
void usbd_ep_close(uint8_t address);
usbd_trans_status_t usbd_ep_write(uint8_t address, uint8_t *data, uint16_t length);
usbd_trans_status_t usbd_ep_read(uint8_t address, uint8_t *data, uint16_t size);
void usbd_ep_stall(uint8_t address);
void usbd_ep_clear_stall(uint8_t address);
bool usbd_ep_is_stalled(uint8_t address);
void usbd_ep_flush(uint8_t address);

/* Submit up to 64 bytes from setup(). The stack handles the status stage. */
usbd_trans_status_t usbd_ctrl_write(uint8_t *data, uint16_t length);
usbd_trans_status_t usbd_ctrl_read(uint8_t *data, uint16_t length);
void usbd_ctrl_stall(void);

void usbd_gen_serial(char serial[12]);

#endif
