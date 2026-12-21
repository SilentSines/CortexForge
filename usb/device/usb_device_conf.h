#ifndef USBD_DEVICE_CONF_H
#define USBD_DEVICE_CONF_H

#define USBD_PRODUCT_ID  0x5730
#define USBD_DESC_MANUFACTURER_STRING "AMSAUDIO"
#define USBD_DESC_PRODUCT_STRING      "AMS XXXX"

#define USBD_USE_CDC
// #define USBD_USE_CUSTOM_HID
// #define USBD_USE_CDC_CUSTOM_HID

#ifdef USBD_USE_CDC
  #include "cdc/cdc_class.h"
  #include "cdc/cdc_desc.h"
  #include "cdc/cdc_io.h"

  #define USBD_CLASS_HANDLER   cdc_class_handler
  #define USBD_DESC_HANDLER    cdc_desc_handler
  #define USBD_MONITOR_FUNC    cdc_monitor
#elif defined USBD_USE_CUSTOM_HID
  #include "custom_hid/custom_hid_class.h"
  #include "custom_hid/custom_hid_desc.h"
  #include "custom_hid/custom_hid_io.h"

  #define USBD_CLASS_HANDLER   custom_hid_class_handler
  #define USBD_DESC_HANDLER    custom_hid_desc_handler
  #define USBD_MONITOR_FUNC    custom_hid_monitor
#elif defined USBD_USE_CDC_CUSTOM_HID
  #include "cdc_custom_hid/cdc_custom_hid_class.h"
  #include "cdc_custom_hid/cdc_custom_hid_desc.h"
  #include "cdc_custom_hid/cdc_custom_hid_io.h"

  #define USBD_CLASS_HANDLER   cdc_custom_hid_class_handler
  #define USBD_DESC_HANDLER    cdc_custom_hid_desc_handler
  #define USBD_MONITOR_FUNC    cdc_custom_hid_monitor
#endif

#endif