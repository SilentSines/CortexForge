#include "usb_port.h"
#include "usb_device_conf.h"

#include "cdc_custom_hid_desc.h"

#ifdef USBD_USE_CDC_CUSTOM_HID

static const uint8_t device_descriptor[] __attribute__((aligned(4))) =
{
    sizeof(tusb_desc_device_t),                  /* bLength */
    TUSB_DESC_DEVICE,                            /* bDescriptorType: device */
    0x00,                                        /* bcdUSB low byte */
    0x02,                                        /* bcdUSB high byte: USB 2.0 */
    TUSB_CLASS_MISC,                             /* bDeviceClass: miscellaneous */
    MISC_SUBCLASS_COMMON,                        /* bDeviceSubClass: common */
    MISC_PROTOCOL_IAD,                           /* bDeviceProtocol: IAD */
    CFG_TUD_ENDPOINT0_SIZE,                      /* bMaxPacketSize0 */
    TU_U16_LOW(USBD_VENDOR_ID),                  /* idVendor low byte */
    TU_U16_HIGH(USBD_VENDOR_ID),                 /* idVendor high byte */
    TU_U16_LOW(USBD_PRODUCT_ID),                 /* idProduct low byte */
    TU_U16_HIGH(USBD_PRODUCT_ID),                /* idProduct high byte */
    0x00,                                        /* bcdDevice low byte */
    0x02,                                        /* bcdDevice high byte: 2.00 */
    CDC_STR_MANUFACTURER,                        /* iManufacturer */
    CDC_STR_PRODUCT,                             /* iProduct */
    CDC_STR_SERIAL,                              /* iSerialNumber */
    0x01                                         /* bNumConfigurations */
};

/* Preserve the original usage page bytes and input flags for the host application. */
static const uint8_t report_descriptor[] __attribute__((aligned(4))) =
{
    HID_USAGE_PAGE_N(0x00FF, 2),                 /* 06 FF 00: original 16-bit Usage Page */
    HID_USAGE(0x01),                             /* 09 01: application usage */
    HID_COLLECTION(HID_COLLECTION_APPLICATION),  /* A1 01: application collection */

    HID_USAGE(0x02),                             /* 09 02: output usage */
    HID_LOGICAL_MIN(0),                          /* 15 00: minimum 0 */
    HID_LOGICAL_MAX_N(255, 2),                   /* 26 FF 00: maximum 255 */
    HID_REPORT_SIZE(8),                          /* 75 08: bits per field */
    HID_REPORT_COUNT(CUSTOM_HID_PACKET),         /* 95 40: bytes per output report */
    HID_OUTPUT(HID_DATA | HID_VARIABLE | HID_ABSOLUTE), /* 91 02: data, variable, absolute */

    HID_USAGE(0x03),                             /* 09 03: input usage */
    HID_LOGICAL_MIN(0),                          /* 15 00: minimum 0 */
    HID_LOGICAL_MAX_N(255, 2),                   /* 26 FF 00: maximum 255 */
    HID_REPORT_SIZE(8),                          /* 75 08: bits per field */
    HID_REPORT_COUNT(CUSTOM_HID_PACKET),         /* 95 40: bytes per input report */
    HID_INPUT(HID_DATA | HID_VARIABLE | HID_ABSOLUTE | TU_BIT(7)), /* 81 82: preserve bit 7 of the original input */
    HID_COLLECTION_END                           /* C0: end collection */
};

static const uint8_t config_descriptor[] __attribute__((aligned(4))) =
{
    /* Configuration descriptor */
    TUD_CONFIG_DESC_LEN,                         /* bLength */
    TUSB_DESC_CONFIGURATION,                     /* bDescriptorType: configuration */
    TU_U16_LOW(CDC_CUSTOM_HID_CONFIG_TOTAL_LEN), /* wTotalLength low byte */
    TU_U16_HIGH(CDC_CUSTOM_HID_CONFIG_TOTAL_LEN), /* wTotalLength high byte */
    0x03,                                        /* bNumInterfaces */
    0x01,                                        /* bConfigurationValue */
    0x00,                                        /* iConfiguration */
    TU_BIT(7) | TUSB_DESC_CONFIG_ATT_SELF_POWERED, /* bmAttributes: self powered */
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

    /* CDC Call Management Functional Descriptor */
    sizeof(cdc_desc_func_call_management_t),     /* bFunctionLength */
    TUSB_DESC_CS_INTERFACE,                      /* bDescriptorType: class interface */
    CDC_FUNC_DESC_CALL_MANAGEMENT,               /* bDescriptorSubtype: call management */
    0x00,                                        /* bmCapabilities */
    CDC_DATA_IF_NUM,                             /* bDataInterface */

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

    /* Interrupt IN endpoint for CDC notifications */
    sizeof(tusb_desc_endpoint_t),                /* bLength */
    TUSB_DESC_ENDPOINT,                          /* bDescriptorType: endpoint */
    CDC_CMD,                                     /* bEndpointAddress */
    TUSB_XFER_INTERRUPT,                         /* bmAttributes: interrupt */
    0x08,                                        /* wMaxPacketSize low byte */
    0x00,                                        /* wMaxPacketSize high byte */
    10,                                          /* bInterval */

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

    /* Bulk IN endpoint */
    sizeof(tusb_desc_endpoint_t),                /* bLength */
    TUSB_DESC_ENDPOINT,                          /* bDescriptorType: endpoint */
    CDC_IN,                                      /* bEndpointAddress */
    TUSB_XFER_BULK,                              /* bmAttributes: bulk */
    CDC_PACKET,                                  /* wMaxPacketSize low byte */
    0x00,                                        /* wMaxPacketSize high byte */
    0,                                           /* bInterval */

    /* Bulk OUT endpoint */
    sizeof(tusb_desc_endpoint_t),                /* bLength */
    TUSB_DESC_ENDPOINT,                          /* bDescriptorType: endpoint */
    CDC_OUT,                                     /* bEndpointAddress */
    TUSB_XFER_BULK,                              /* bmAttributes: bulk */
    CDC_PACKET,                                  /* wMaxPacketSize low byte */
    0x00,                                        /* wMaxPacketSize high byte */
    0,                                           /* bInterval */

    /* Custom HID Interface Association Descriptor */
    sizeof(tusb_desc_interface_assoc_t),         /* bLength */
    TUSB_DESC_INTERFACE_ASSOCIATION,             /* bDescriptorType: IAD */
    CUSTOM_HID_IF_NUM,                           /* bFirstInterface */
    0x01,                                        /* bInterfaceCount */
    TUSB_CLASS_HID,                              /* bFunctionClass: HID */
    HID_SUBCLASS_NONE,                           /* bFunctionSubClass */
    HID_ITF_PROTOCOL_NONE,                       /* bFunctionProtocol */
    0x00,                                        /* iFunction */

    /* HID interface */
    sizeof(tusb_desc_interface_t),               /* bLength */
    TUSB_DESC_INTERFACE,                         /* bDescriptorType: interface */
    CUSTOM_HID_IF_NUM,                           /* bInterfaceNumber */
    0x00,                                        /* bAlternateSetting */
    0x02,                                        /* bNumEndpoints */
    TUSB_CLASS_HID,                              /* bInterfaceClass: HID */
    HID_SUBCLASS_NONE,                           /* bInterfaceSubClass */
    HID_ITF_PROTOCOL_NONE,                       /* bInterfaceProtocol */
    0x00,                                        /* iInterface */

    /* HID descriptor */
    sizeof(tusb_hid_descriptor_hid_t),           /* bLength */
    HID_DESC_TYPE_HID,                           /* bDescriptorType: HID */
    0x10,                                        /* bcdHID low byte */
    0x01,                                        /* bcdHID high byte: HID 1.10 */
    0x00,                                        /* bCountryCode */
    0x01,                                        /* bNumDescriptors */
    HID_DESC_TYPE_REPORT,                        /* bDescriptorType: report */
    TU_U16_LOW(CUSTOM_HID_REPORT_LEN),           /* wDescriptorLength low byte */
    TU_U16_HIGH(CUSTOM_HID_REPORT_LEN),          /* wDescriptorLength high byte */

    /* Interrupt IN endpoint */
    sizeof(tusb_desc_endpoint_t),                /* bLength */
    TUSB_DESC_ENDPOINT,                          /* bDescriptorType: endpoint */
    CUSTOM_HID_IN,                               /* bEndpointAddress */
    TUSB_XFER_INTERRUPT,                         /* bmAttributes: interrupt */
    CUSTOM_HID_PACKET,                           /* wMaxPacketSize low byte */
    0x00,                                        /* wMaxPacketSize high byte */
    CUSTOM_HID_INTERVAL,                         /* bInterval: milliseconds */

    /* Interrupt OUT endpoint */
    sizeof(tusb_desc_endpoint_t),                /* bLength */
    TUSB_DESC_ENDPOINT,                          /* bDescriptorType: endpoint */
    CUSTOM_HID_OUT,                              /* bEndpointAddress */
    TUSB_XFER_INTERRUPT,                         /* bmAttributes: interrupt */
    CUSTOM_HID_PACKET,                           /* wMaxPacketSize low byte */
    0x00,                                        /* wMaxPacketSize high byte */
    CUSTOM_HID_INTERVAL                          /* bInterval: milliseconds */
};

TU_VERIFY_STATIC(sizeof(device_descriptor) == sizeof(tusb_desc_device_t), "Invalid device descriptor length");
TU_VERIFY_STATIC(sizeof(config_descriptor) == CDC_CUSTOM_HID_CONFIG_TOTAL_LEN, "Invalid CDC + HID configuration length");
TU_VERIFY_STATIC(sizeof(report_descriptor) == CUSTOM_HID_REPORT_LEN, "Invalid HID report descriptor length");

const uint8_t *cdc_custom_hid_descriptor(uint8_t type, uint16_t *length)
{
    switch (type)
    {
        case HID_DESC_TYPE_HID :    *length = sizeof(tusb_hid_descriptor_hid_t);
                                    return config_descriptor + CUSTOM_HID_INTERFACE_OFFSET + sizeof(tusb_desc_interface_t);

        case HID_DESC_TYPE_REPORT : *length = sizeof(report_descriptor);
                                    return report_descriptor;

        default :   return NULL;
    }
}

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

        case 4 :    text = "CDC+HID Composite Config";
                    break;

        case 5 :    text = "Virtual ComPort Interface";
                    break;

        case 6 :    text = "Custom HID Interface";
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
