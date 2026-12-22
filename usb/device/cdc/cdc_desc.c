#include "usb_port.h"
#include "usb_device_conf.h"

#include "cdc_desc.h"

#ifdef USBD_USE_CDC

static const uint8_t device_descriptor[] __attribute__((aligned(4))) =
{
    sizeof(tusb_desc_device_t),                  /* bLength */
    TUSB_DESC_DEVICE,                            /* bDescriptorType: device */
    0x00,                                        /* bcdUSB low byte */
    0x02,                                        /* bcdUSB high byte: USB 2.0 */
    TUSB_CLASS_CDC,                              /* bDeviceClass: CDC */
    0x00,                                        /* bDeviceSubClass */
    0x00,                                        /* bDeviceProtocol */
    CFG_TUD_ENDPOINT0_SIZE,                      /* bMaxPacketSize0 */
    TU_U16_LOW(USBD_VENDOR_ID),                  /* idVendor low byte */
    TU_U16_HIGH(USBD_VENDOR_ID),                 /* idVendor high byte */
    TU_U16_LOW(USBD_PRODUCT_ID),                 /* idProduct low byte */
    TU_U16_HIGH(USBD_PRODUCT_ID),                /* idProduct high byte */
    0x00,                                        /* bcdDevice low byte */
    0x01,                                        /* bcdDevice high byte: 1.00 */
    CDC_STR_MANUFACTURER,                        /* iManufacturer */
    CDC_STR_PRODUCT,                             /* iProduct */
    CDC_STR_SERIAL,                              /* iSerialNumber */
    0x01                                         /* bNumConfigurations */
};

/* IAD + CDC control interface + CDC data interface. */
static const uint8_t config_descriptor[] __attribute__((aligned(4))) =
{
    /* Configuration descriptor */
    TUD_CONFIG_DESC_LEN,                         /* bLength */
    TUSB_DESC_CONFIGURATION,                     /* bDescriptorType: configuration */
    TU_U16_LOW(CDC_CONFIG_TOTAL_LEN),            /* wTotalLength low byte */
    TU_U16_HIGH(CDC_CONFIG_TOTAL_LEN),           /* wTotalLength high byte */
    0x02,                                        /* bNumInterfaces */
    0x01,                                        /* bConfigurationValue */
    0x00,                                        /* iConfiguration */
    TU_BIT(7),                                   /* bmAttributes: bus powered */
    TUSB_DESC_CONFIG_POWER_MA(100),              /* bMaxPower: 100 mA */

    /* Interface Association Descriptor */
    sizeof(tusb_desc_interface_assoc_t),         /* bLength */
    TUSB_DESC_INTERFACE_ASSOCIATION,             /* bDescriptorType: IAD */
    CDC_CTRL_IF_NUM,                             /* bFirstInterface */
    0x02,                                        /* bInterfaceCount */
    TUSB_CLASS_CDC,                              /* bFunctionClass: CDC */
    CDC_COMM_SUBCLASS_ABSTRACT_CONTROL_MODEL,    /* bFunctionSubClass: ACM */
    CDC_COMM_PROTOCOL_ATCOMMAND,                 /* bFunctionProtocol: AT commands */
    0x00,                                        /* iFunction */

    /* CDC control interface */
    sizeof(tusb_desc_interface_t),               /* bLength */
    TUSB_DESC_INTERFACE,                         /* bDescriptorType: interface */
    CDC_CTRL_IF_NUM,                             /* bInterfaceNumber */
    0x00,                                        /* bAlternateSetting */
    0x01,                                        /* bNumEndpoints */
    TUSB_CLASS_CDC,                              /* bInterfaceClass: CDC */
    CDC_COMM_SUBCLASS_ABSTRACT_CONTROL_MODEL,    /* bInterfaceSubClass: ACM */
    CDC_COMM_PROTOCOL_ATCOMMAND,                 /* bInterfaceProtocol */
    0x00,                                        /* iInterface */

    /* CDC Header Functional Descriptor */
    sizeof(cdc_desc_func_header_t),              /* bFunctionLength */
    TUSB_DESC_CS_INTERFACE,                      /* bDescriptorType: class interface */
    CDC_FUNC_DESC_HEADER,                        /* bDescriptorSubtype: header */
    0x10,                                        /* bcdCDC low byte */
    0x01,                                        /* bcdCDC high byte: CDC 1.10 */

    /* CDC ACM Functional Descriptor */
    sizeof(cdc_desc_func_acm_t),                 /* bFunctionLength */
    TUSB_DESC_CS_INTERFACE,                      /* bDescriptorType: class interface */
    CDC_FUNC_DESC_ABSTRACT_CONTROL_MANAGEMENT,   /* bDescriptorSubtype: ACM */
    0x02,                                        /* bmCapabilities */

    /* CDC Union Functional Descriptor */
    sizeof(cdc_desc_func_union_t),               /* bFunctionLength */
    TUSB_DESC_CS_INTERFACE,                      /* bDescriptorType: class interface */
    CDC_FUNC_DESC_UNION,                         /* bDescriptorSubtype: union */
    CDC_CTRL_IF_NUM,                             /* bControlInterface */
    CDC_DATA_IF_NUM,                             /* bSubordinateInterface0 */

    /* CDC Call Management Functional Descriptor */
    sizeof(cdc_desc_func_call_management_t),     /* bFunctionLength */
    TUSB_DESC_CS_INTERFACE,                      /* bDescriptorType: class interface */
    CDC_FUNC_DESC_CALL_MANAGEMENT,               /* bDescriptorSubtype: call management */
    0x00,                                        /* bmCapabilities */
    CDC_DATA_IF_NUM,                             /* bDataInterface */

    /* Interrupt IN endpoint for CDC notifications */
    sizeof(tusb_desc_endpoint_t),                /* bLength */
    TUSB_DESC_ENDPOINT,                          /* bDescriptorType: endpoint */
    CDC_CMD,                                     /* bEndpointAddress */
    TUSB_XFER_INTERRUPT,                         /* bmAttributes: interrupt */
    0x08,                                        /* wMaxPacketSize low byte */
    0x00,                                        /* wMaxPacketSize high byte */
    16,                                          /* bInterval */

    /* CDC data interface */
    sizeof(tusb_desc_interface_t),               /* bLength */
    TUSB_DESC_INTERFACE,                         /* bDescriptorType: interface */
    CDC_DATA_IF_NUM,                             /* bInterfaceNumber */
    0x00,                                        /* bAlternateSetting */
    0x02,                                        /* bNumEndpoints */
    TUSB_CLASS_CDC_DATA,                         /* bInterfaceClass: CDC data */
    0x00,                                        /* bInterfaceSubClass */
    0x00,                                        /* bInterfaceProtocol */
    0x00,                                        /* iInterface */

    /* Bulk OUT endpoint */
    sizeof(tusb_desc_endpoint_t),                /* bLength */
    TUSB_DESC_ENDPOINT,                          /* bDescriptorType: endpoint */
    CDC_OUT,                                     /* bEndpointAddress */
    TUSB_XFER_BULK,                              /* bmAttributes: bulk */
    CDC_PACKET,                                  /* wMaxPacketSize low byte */
    0x00,                                        /* wMaxPacketSize high byte */
    0,                                           /* bInterval */

    /* Bulk IN endpoint */
    sizeof(tusb_desc_endpoint_t),                /* bLength */
    TUSB_DESC_ENDPOINT,                          /* bDescriptorType: endpoint */
    CDC_IN,                                      /* bEndpointAddress */
    TUSB_XFER_BULK,                              /* bmAttributes: bulk */
    CDC_PACKET,                                  /* wMaxPacketSize low byte */
    0x00,                                        /* wMaxPacketSize high byte */
    0                                            /* bInterval */
};

TU_VERIFY_STATIC(sizeof(device_descriptor) == sizeof(tusb_desc_device_t), "Invalid device descriptor length");
TU_VERIFY_STATIC(sizeof(config_descriptor) == CDC_CONFIG_TOTAL_LEN, "Invalid CDC configuration length");

const uint8_t *tud_descriptor_device_cb(void)
{
    return device_descriptor;
}

const uint8_t *tud_descriptor_configuration_cb(uint8_t index)
{
    return index == 0 ? config_descriptor : NULL;
}

const uint16_t *tud_descriptor_string_cb(uint8_t index, uint16_t langid)
{
    static uint16_t descriptor[64];
    char serial[13];
    const char *text;
    (void)langid;

    switch (index)
    {
        case 0 :    descriptor[0] = (TUSB_DESC_STRING << 8) | 4;
                    descriptor[1] = 0x0409;
                    return descriptor;

        case CDC_STR_MANUFACTURER : text = USBD_DESC_MANUFACTURER_STRING;
                                    break;

        case CDC_STR_PRODUCT :  text = USBD_DESC_PRODUCT_STRING;
                                break;

        case CDC_STR_SERIAL :   usb_gen_serial(serial);
                                serial[12] = '\0';
                                text = serial;
                                break;

        case 4 :    text = "CDC Configuration";
                    break;

        case 5 :    text = "CDC ACM";
                    break;

        default :   return NULL;
    }

    uint8_t length = 0;
    while (length < 63 && text[length])
    {
        descriptor[length + 1] = (uint8_t)text[length];
        ++length;
    }
    descriptor[0] = (TUSB_DESC_STRING << 8) | (2 + 2 * length);
    return descriptor;
}

#endif
