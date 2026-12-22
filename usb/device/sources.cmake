# USB class sources
set(USB_DEVICE_SOURCE
    ${CMAKE_CURRENT_LIST_DIR}/usb_device.c
    ${CMAKE_CURRENT_LIST_DIR}/cdc/cdc_class.c
    ${CMAKE_CURRENT_LIST_DIR}/cdc/cdc_desc.c
    ${CMAKE_CURRENT_LIST_DIR}/cdc/cdc_io.c
    ${CMAKE_CURRENT_LIST_DIR}/custom_hid/custom_hid_class.c
    ${CMAKE_CURRENT_LIST_DIR}/custom_hid/custom_hid_desc.c
    ${CMAKE_CURRENT_LIST_DIR}/custom_hid/custom_hid_io.c
    ${CMAKE_CURRENT_LIST_DIR}/cdc_custom_hid/cdc_custom_hid_class.c
    ${CMAKE_CURRENT_LIST_DIR}/cdc_custom_hid/cdc_custom_hid_desc.c
    ${CMAKE_CURRENT_LIST_DIR}/cdc_custom_hid/cdc_custom_hid_io.c
)
