#ifndef CDC_DESC_H
#define CDC_DESC_H

/* CDC endpoints and packet size */
#define CDC_PACKET 64

#define CDC_CMD 0x81
#define CDC_IN  0x82
#define CDC_OUT 0x02

/* CDC interfaces */
#define CDC_CTRL_IF_NUM       0
#define CDC_DATA_IF_NUM       1

/* Descriptor lengths */
#define USB_DESC_LEN_DEVICE        18
#define USB_DESC_LEN_CONFIG        9
#define USB_DESC_LEN_IAD           8
#define USB_DESC_LEN_INTERFACE     9
#define USB_DESC_LEN_ENDPOINT      7

#define CDC_FUNC_LEN_HEADER        5
#define CDC_FUNC_LEN_ACM           4
#define CDC_FUNC_LEN_UNION         5
#define CDC_FUNC_LEN_CALL_MGMT     5

#define CDC_CONFIG_TOTAL_LEN ( \
    USB_DESC_LEN_CONFIG + USB_DESC_LEN_IAD + USB_DESC_LEN_INTERFACE + \
    CDC_FUNC_LEN_HEADER + CDC_FUNC_LEN_ACM + CDC_FUNC_LEN_UNION + \
    CDC_FUNC_LEN_CALL_MGMT + USB_DESC_LEN_ENDPOINT + \
    USB_DESC_LEN_INTERFACE + USB_DESC_LEN_ENDPOINT + USB_DESC_LEN_ENDPOINT )

/* Standard descriptor types */
#define CDC_DESC_TYPE_DEVICE       0x01
#define CDC_DESC_TYPE_CONFIG       0x02
#define CDC_DESC_TYPE_STRING       0x03
#define CDC_DESC_TYPE_INTERFACE    0x04
#define CDC_DESC_TYPE_ENDPOINT     0x05
#define CDC_DESC_TYPE_IAD          0x0B

/* CDC class-specific descriptor type / subtype */
#define CDC_CS_INTERFACE           0x24  
#define CDC_SUBTYPE_HEADER         0x00  
#define CDC_SUBTYPE_CALL_MGMT      0x01 
#define CDC_SUBTYPE_ACM            0x02  
#define CDC_SUBTYPE_UNION          0x06 

/* CDC device/interface class codes */
#define CDC_DEVICE_CLASS           0x02
#define CDC_IF_CLASS_COMM          0x02
#define CDC_IF_CLASS_DATA          0x0A
#define CDC_IF_SUBCLASS_ACM        0x02
#define CDC_IF_PROTOCOL_AT         0x01
#define CDC_IAD_CLASS              0x02
#define CDC_IAD_SUBCLASS_ACM       0x02
#define CDC_IAD_PROTOCOL_AT        0x01

/* String indices */
#define CDC_STR_MANUFACTURER       1
#define CDC_STR_PRODUCT            2
#define CDC_STR_SERIAL             3

extern const usbd_desc_table_t cdc_desc_handler;

#endif