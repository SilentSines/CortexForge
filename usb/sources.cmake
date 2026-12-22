set(TINYUSB_DIR "${CMAKE_CURRENT_LIST_DIR}/tinyusb/src")

if(USB_DRIVER STREQUAL "FSDEV")
    set(USB_IP_DIR "${TINYUSB_DIR}/portable/st/stm32_fsdev")
    set(USB_COMMON fsdev_common.c)
    set(USB_DCD dcd_stm32_fsdev.c)
    set(USB_HCD hcd_stm32_fsdev.c)
elseif(USB_DRIVER STREQUAL "DWC2")
    set(USB_IP_DIR "${TINYUSB_DIR}/portable/synopsys/dwc2")
    set(USB_COMMON dwc2_common.c)
    set(USB_DCD dcd_dwc2.c)
    set(USB_HCD hcd_dwc2.c)
else()
    message(FATAL_ERROR "Unknown TinyUSB controller: ${USB_DRIVER}")
endif()

set(TINYUSB_SOURCE
    ${TINYUSB_DIR}/tusb.c
    ${TINYUSB_DIR}/common/tusb_fifo.c
    ${USB_IP_DIR}/${USB_COMMON}
)
if("DEVICE" IN_LIST USB_PORTS)
    list(APPEND TINYUSB_SOURCE
        ${TINYUSB_DIR}/device/usbd.c
        ${USB_IP_DIR}/${USB_DCD}
    )
endif()
if("HOST" IN_LIST USB_PORTS)
    list(APPEND TINYUSB_SOURCE
        ${TINYUSB_DIR}/host/usbh.c
        ${USB_IP_DIR}/${USB_HCD}
    )
endif()
