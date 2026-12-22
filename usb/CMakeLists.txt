set(USB_PORTS "${USB_PORT0}" "${USB_PORT1}")
foreach(role IN LISTS USB_PORTS)
    if(NOT role MATCHES "^(NONE|DEVICE|HOST)$")
        message(FATAL_ERROR "Invalid USB port role '${role}'. Expected NONE, DEVICE or HOST.")
    endif()
endforeach()

if(USB_PORT0 STREQUAL USB_PORT1)
    message(FATAL_ERROR "Assign at least one USB port and use each role only once.")
endif()

if(PLATFORM STREQUAL "at32f403a" OR PLATFORM STREQUAL "stm32f103")
    if(NOT USB_PORT0 STREQUAL "DEVICE" OR NOT USB_PORT1 STREQUAL "NONE")
        message(FATAL_ERROR "${PLATFORM} only supports USB_PORT0 DEVICE")
    endif()
endif()

include(${CMAKE_CURRENT_LIST_DIR}/sources.cmake)

add_library(tinyusb OBJECT ${TINYUSB_SOURCE})
target_include_directories(tinyusb PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}
    ${TINYUSB_DIR}
)
target_compile_options(tinyusb PRIVATE ${MCU_FLAGS})
target_compile_definitions(tinyusb PRIVATE ${PROJECT_DEFINES} PUBLIC
    CFG_TUSB_MCU=${USB_MCU}
    CFG_TUSB_RHPORT0_MODE=OPT_MODE_${USB_PORT0}
    CFG_TUSB_RHPORT1_MODE=OPT_MODE_${USB_PORT1}
)

add_library(usb OBJECT usb_port.c)
if("DEVICE" IN_LIST USB_PORTS)
    include(${CMAKE_CURRENT_LIST_DIR}/device/sources.cmake)
    target_sources(usb PRIVATE ${USB_DEVICE_SOURCE})
    target_include_directories(usb PUBLIC ${CMAKE_CURRENT_LIST_DIR}/device)
endif()
if("HOST" IN_LIST USB_PORTS)
    include(${CMAKE_CURRENT_LIST_DIR}/host/sources.cmake)
    target_sources(usb PRIVATE ${USB_HOST_SOURCE})
    target_include_directories(usb PUBLIC ${CMAKE_CURRENT_LIST_DIR}/host)
endif()

target_compile_options(usb PRIVATE ${MCU_FLAGS})
target_compile_definitions(usb PRIVATE ${PROJECT_DEFINES})
target_link_libraries(usb PRIVATE tinyusb)
