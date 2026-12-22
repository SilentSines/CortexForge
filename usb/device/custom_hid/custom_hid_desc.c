#include "usb_port.h"
#include "usb_device_conf.h"
#include "custom_hid_desc.h"

#ifdef USBD_USE_CUSTOM_HID

#include "class/hid/hid.h"

static const uint8_t device_descriptor[] __attribute__((aligned(4))) =
{
    USB_DESC_LEN_DEVICE,                /* bLength */
    TUSB_DESC_DEVICE,                   /* bDescriptorType: device */
    0x00,                               /* bcdUSB low byte */
    0x02,                               /* bcdUSB high byte: USB 2.0 */
    0x00,                               /* bDeviceClass: defined by interface */
    0x00,                               /* bDeviceSubClass */
    0x00,                               /* bDeviceProtocol */
    CFG_TUD_ENDPOINT0_SIZE,             /* bMaxPacketSize0 */
    (uint8_t)(USBD_VENDOR_ID & 0xFF),   /* idVendor low byte */
    (uint8_t)(USBD_VENDOR_ID >> 8),     /* idVendor high byte */
    (uint8_t)(USBD_PRODUCT_ID & 0xFF),  /* idProduct low byte */
    (uint8_t)(USBD_PRODUCT_ID >> 8),    /* idProduct high byte */
    0x00,                               /* bcdDevice low byte */
    0x02,                               /* bcdDevice high byte: 2.00 */
    CUSTOM_HID_STR_MANUFACTURER,        /* iManufacturer */
    CUSTOM_HID_STR_PRODUCT,             /* iProduct */
    CUSTOM_HID_STR_SERIAL,              /* iSerialNumber */
    0x01                                /* bNumConfigurations */
};

/* Preserve the original usage page bytes and input flags for the host application. */
static const uint8_t report_descriptor[] __attribute__((aligned(4))) =
{
    0x06,                               /* Usage Page (16-bit) */
    0xFF,                               /* Usage Page low byte */
    0x00,                               /* Usage Page high byte: 0x00FF */
    0x09,                               /* Usage */
    0x01,                               /* Application usage */
    0xA1,                               /* Collection */
    0x01,                               /* Application */

    0x09,                               /* Usage */
    0x02,                               /* Output usage */
    0x15,                               /* Logical Minimum */
    0x00,                               /* Minimum: 0 */
    0x26,                               /* Logical Maximum (16-bit) */
    0xFF,                               /* Maximum low byte */
    0x00,                               /* Maximum high byte: 255 */
    0x75,                               /* Report Size */
    0x08,                               /* Bits per field */
    0x95,                               /* Report Count */
    CUSTOM_HID_PACKET,                  /* Output bytes per report */
    0x91,                               /* Output */
    0x02,                               /* Data, Variable, Absolute */

    0x09,                               /* Usage */
    0x03,                               /* Input usage */
    0x15,                               /* Logical Minimum */
    0x00,                               /* Minimum: 0 */
    0x26,                               /* Logical Maximum (16-bit) */
    0xFF,                               /* Maximum low byte */
    0x00,                               /* Maximum high byte: 255 */
    0x75,                               /* Report Size */
    0x08,                               /* Bits per field */
    0x95,                               /* Report Count */
    CUSTOM_HID_PACKET,                  /* Input bytes per report */
    0x81,                               /* Input */
    0x82,                               /* Data, Variable, Absolute, bit 7 as in original */
    0xC0                                /* End Collection */
};

static const uint8_t config_descriptor[] __attribute__((aligned(4))) =
{
    /* Configuration descriptor */
    USB_DESC_LEN_CONFIG,                /* bLength */
    TUSB_DESC_CONFIGURATION,            /* bDescriptorType: configuration */
    (uint8_t)(CUSTOM_HID_CONFIG_TOTAL_LEN & 0xFF), /* wTotalLength low byte */
    (uint8_t)(CUSTOM_HID_CONFIG_TOTAL_LEN >> 8),   /* wTotalLength high byte */
    0x01,                               /* bNumInterfaces */
    0x01,                               /* bConfigurationValue */
    0x00,                               /* iConfiguration */
    0xC0,                               /* bmAttributes: self powered */
    50,                                 /* bMaxPower: 100 mA */

    /* HID interface */
    USB_DESC_LEN_INTERFACE,             /* bLength */
    TUSB_DESC_INTERFACE,                /* bDescriptorType: interface */
    CUSTOM_HID_IF_NUM,                  /* bInterfaceNumber */
    0x00,                               /* bAlternateSetting */
    0x02,                               /* bNumEndpoints */
    TUSB_CLASS_HID,                     /* bInterfaceClass: HID */
    HID_SUBCLASS_NONE,                  /* bInterfaceSubClass */
    HID_ITF_PROTOCOL_NONE,              /* bInterfaceProtocol */
    0x00,                               /* iInterface */

    /* HID descriptor */
    CUSTOM_HID_DESC_LEN,                /* bLength */
    HID_DESC_TYPE_HID,                  /* bDescriptorType: HID */
    0x10,                               /* bcdHID low byte */
    0x01,                               /* bcdHID high byte: HID 1.10 */
    0x00,                               /* bCountryCode */
    0x01,                               /* bNumDescriptors */
    HID_DESC_TYPE_REPORT,               /* bDescriptorType: report */
    (uint8_t)(sizeof(report_descriptor) & 0xFF), /* wDescriptorLength low byte */
    (uint8_t)(sizeof(report_descriptor) >> 8),   /* wDescriptorLength high byte */

    /* Interrupt IN endpoint */
    USB_DESC_LEN_ENDPOINT,              /* bLength */
    TUSB_DESC_ENDPOINT,                 /* bDescriptorType: endpoint */
    CUSTOM_HID_IN,                      /* bEndpointAddress */
    TUSB_XFER_INTERRUPT,                /* bmAttributes: interrupt */
    CUSTOM_HID_PACKET,                  /* wMaxPacketSize low byte */
    0x00,                               /* wMaxPacketSize high byte */
    CUSTOM_HID_INTERVAL,                /* bInterval: milliseconds */

    /* Interrupt OUT endpoint */
    USB_DESC_LEN_ENDPOINT,              /* bLength */
    TUSB_DESC_ENDPOINT,                 /* bDescriptorType: endpoint */
    CUSTOM_HID_OUT,                     /* bEndpointAddress */
    TUSB_XFER_INTERRUPT,                /* bmAttributes: interrupt */
    CUSTOM_HID_PACKET,                  /* wMaxPacketSize low byte */
    0x00,                               /* wMaxPacketSize high byte */
    CUSTOM_HID_INTERVAL                 /* bInterval: milliseconds */
};

TU_VERIFY_STATIC(sizeof(device_descriptor) == USB_DESC_LEN_DEVICE, "Invalid device descriptor length");
TU_VERIFY_STATIC(sizeof(config_descriptor) == CUSTOM_HID_CONFIG_TOTAL_LEN, "Invalid HID configuration length");
TU_VERIFY_STATIC(sizeof(report_descriptor) == CUSTOM_HID_REPORT_LEN, "Invalid HID report descriptor length");

const uint8_t *custom_hid_descriptor(uint8_t type, uint16_t *length)
{
    switch (type)
    {
        case HID_DESC_TYPE_HID:
            *length = CUSTOM_HID_DESC_LEN;
            return config_descriptor + USB_DESC_LEN_CONFIG + USB_DESC_LEN_INTERFACE;
        case HID_DESC_TYPE_REPORT:
            *length = sizeof(report_descriptor);
            return report_descriptor;
        default:
            return NULL;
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
        case 0:
            descriptor[0] = (TUSB_DESC_STRING << 8) | 4;
            descriptor[1] = 0x0409;
            return descriptor;
        case CUSTOM_HID_STR_MANUFACTURER:
            text = USBD_DESC_MANUFACTURER_STRING;
            break;
        case CUSTOM_HID_STR_PRODUCT:
            text = USBD_DESC_PRODUCT_STRING;
            break;
        case CUSTOM_HID_STR_SERIAL:
            usb_gen_serial(serial);
            serial[12] = '\0';
            text = serial;
            break;
        case 4:
            text = "Custom HID Config";
            break;
        case 5:
            text = "Custom HID Interface";
            break;
        default:
            return NULL;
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
