#include "usb_port.h"
#include "usb_device_conf.h"

#include "cdc_desc.h"

#ifdef USBD_USE_CDC

static const uint8_t device_descriptor[] __attribute__((aligned(4))) =
{
    USB_DESC_LEN_DEVICE,                /* bLength */
    CDC_DESC_TYPE_DEVICE,               /* bDescriptorType: device */
    0x00,                               /* bcdUSB low byte */
    0x02,                               /* bcdUSB high byte: USB 2.0 */
    CDC_DEVICE_CLASS,                   /* bDeviceClass: CDC */
    0x00,                               /* bDeviceSubClass */
    0x00,                               /* bDeviceProtocol */
    CDC_PACKET,                         /* bMaxPacketSize0 */
    (uint8_t)(USBD_VENDOR_ID & 0xFF),   /* idVendor low byte */
    (uint8_t)(USBD_VENDOR_ID >> 8),     /* idVendor high byte */
    (uint8_t)(USBD_PRODUCT_ID & 0xFF),  /* idProduct low byte */
    (uint8_t)(USBD_PRODUCT_ID >> 8),    /* idProduct high byte */
    0x00,                               /* bcdDevice low byte */
    0x01,                               /* bcdDevice high byte: 1.00 */
    CDC_STR_MANUFACTURER,               /* iManufacturer */
    CDC_STR_PRODUCT,                    /* iProduct */
    CDC_STR_SERIAL,                     /* iSerialNumber */
    0x01                                /* bNumConfigurations */
};

/* IAD + CDC control interface + CDC data interface. */
static const uint8_t config_descriptor[] __attribute__((aligned(4))) =
{
    /* Configuration descriptor */
    USB_DESC_LEN_CONFIG,                /* bLength */
    CDC_DESC_TYPE_CONFIG,               /* bDescriptorType: configuration */
    (uint8_t)(CDC_CONFIG_TOTAL_LEN & 0xFF), /* wTotalLength low byte */
    (uint8_t)(CDC_CONFIG_TOTAL_LEN >> 8),   /* wTotalLength high byte */
    0x02,                               /* bNumInterfaces */
    0x01,                               /* bConfigurationValue */
    0x00,                               /* iConfiguration */
    0x80,                               /* bmAttributes: bus powered */
    50,                                 /* bMaxPower: 100 mA */

    /* Interface Association Descriptor */
    USB_DESC_LEN_IAD,                   /* bLength */
    CDC_DESC_TYPE_IAD,                  /* bDescriptorType: IAD */
    CDC_CTRL_IF_NUM,                    /* bFirstInterface */
    0x02,                               /* bInterfaceCount */
    CDC_IAD_CLASS,                      /* bFunctionClass: CDC */
    CDC_IAD_SUBCLASS_ACM,               /* bFunctionSubClass: ACM */
    CDC_IAD_PROTOCOL_AT,                /* bFunctionProtocol: AT commands */
    0x00,                               /* iFunction */

    /* CDC control interface */
    USB_DESC_LEN_INTERFACE,             /* bLength */
    CDC_DESC_TYPE_INTERFACE,            /* bDescriptorType: interface */
    CDC_CTRL_IF_NUM,                    /* bInterfaceNumber */
    0x00,                               /* bAlternateSetting */
    0x01,                               /* bNumEndpoints */
    CDC_IF_CLASS_COMM,                  /* bInterfaceClass: CDC */
    CDC_IF_SUBCLASS_ACM,                /* bInterfaceSubClass: ACM */
    CDC_IF_PROTOCOL_AT,                 /* bInterfaceProtocol */
    0x00,                               /* iInterface */

    /* CDC Header Functional Descriptor */
    CDC_FUNC_LEN_HEADER,                /* bFunctionLength */
    CDC_CS_INTERFACE,                   /* bDescriptorType: class interface */
    CDC_SUBTYPE_HEADER,                 /* bDescriptorSubtype: header */
    0x10,                               /* bcdCDC low byte */
    0x01,                               /* bcdCDC high byte: CDC 1.10 */

    /* CDC ACM Functional Descriptor */
    CDC_FUNC_LEN_ACM,                   /* bFunctionLength */
    CDC_CS_INTERFACE,                   /* bDescriptorType: class interface */
    CDC_SUBTYPE_ACM,                    /* bDescriptorSubtype: ACM */
    0x02,                               /* bmCapabilities */

    /* CDC Union Functional Descriptor */
    CDC_FUNC_LEN_UNION,                 /* bFunctionLength */
    CDC_CS_INTERFACE,                   /* bDescriptorType: class interface */
    CDC_SUBTYPE_UNION,                  /* bDescriptorSubtype: union */
    CDC_CTRL_IF_NUM,                    /* bControlInterface */
    CDC_DATA_IF_NUM,                    /* bSubordinateInterface0 */

    /* CDC Call Management Functional Descriptor */
    CDC_FUNC_LEN_CALL_MGMT,             /* bFunctionLength */
    CDC_CS_INTERFACE,                   /* bDescriptorType: class interface */
    CDC_SUBTYPE_CALL_MGMT,              /* bDescriptorSubtype: call management */
    0x00,                               /* bmCapabilities */
    CDC_DATA_IF_NUM,                    /* bDataInterface */

    /* Interrupt IN endpoint for CDC notifications */
    USB_DESC_LEN_ENDPOINT,              /* bLength */
    CDC_DESC_TYPE_ENDPOINT,             /* bDescriptorType: endpoint */
    CDC_CMD,                            /* bEndpointAddress */
    0x03,                               /* bmAttributes: interrupt */
    0x08,                               /* wMaxPacketSize low byte */
    0x00,                               /* wMaxPacketSize high byte */
    16,                                 /* bInterval */

    /* CDC data interface */
    USB_DESC_LEN_INTERFACE,             /* bLength */
    CDC_DESC_TYPE_INTERFACE,            /* bDescriptorType: interface */
    CDC_DATA_IF_NUM,                    /* bInterfaceNumber */
    0x00,                               /* bAlternateSetting */
    0x02,                               /* bNumEndpoints */
    CDC_IF_CLASS_DATA,                  /* bInterfaceClass: CDC data */
    0x00,                               /* bInterfaceSubClass */
    0x00,                               /* bInterfaceProtocol */
    0x00,                               /* iInterface */

    /* Bulk OUT endpoint */
    USB_DESC_LEN_ENDPOINT,              /* bLength */
    CDC_DESC_TYPE_ENDPOINT,             /* bDescriptorType: endpoint */
    CDC_OUT,                            /* bEndpointAddress */
    0x02,                               /* bmAttributes: bulk */
    CDC_PACKET,                         /* wMaxPacketSize low byte */
    0x00,                               /* wMaxPacketSize high byte */
    0,                                  /* bInterval */

    /* Bulk IN endpoint */
    USB_DESC_LEN_ENDPOINT,              /* bLength */
    CDC_DESC_TYPE_ENDPOINT,             /* bDescriptorType: endpoint */
    CDC_IN,                             /* bEndpointAddress */
    0x02,                               /* bmAttributes: bulk */
    CDC_PACKET,                         /* wMaxPacketSize low byte */
    0x00,                               /* wMaxPacketSize high byte */
    0                                   /* bInterval */
};

TU_VERIFY_STATIC(sizeof(device_descriptor) == USB_DESC_LEN_DEVICE, "Invalid device descriptor length");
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
        case 0 :    descriptor[0] = (CDC_DESC_TYPE_STRING << 8) | 4;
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
    descriptor[0] = (CDC_DESC_TYPE_STRING << 8) | (2 + 2 * length);
    return descriptor;
}

#endif