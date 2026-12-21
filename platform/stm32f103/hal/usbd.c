#include "hal.h"
#include "stm32f1xx_hal_pcd.h"

/* STM32 USB Device library to peripheral controller driver. */
#define USB_EP_COUNT  8
#define USB_PMA_BYTES 512

static PCD_HandleTypeDef pcd;
static const usbd_class_ops_t *class_ops;
static const usbd_desc_table_t *descriptors;

/* The F103 PCD copies a whole OUT packet before notifying the class. */
static uint8_t ep0_packet[USB_MAX_EP0_SIZE];
static uint8_t *ep0_destination;

static void usb_clock48m_select(void)
{
    /* system_clock_config uses the PLL as SYSCLK. */
    if (__HAL_RCC_GET_SYSCLK_SOURCE() != RCC_SYSCLKSOURCE_STATUS_PLLCLK)
        hal_error_handler();

    switch (HAL_RCC_GetSysClockFreq())
    {
        case 72000000: __HAL_RCC_USB_CONFIG(RCC_USBCLKSOURCE_PLL_DIV1_5); break;
        case 48000000: __HAL_RCC_USB_CONFIG(RCC_USBCLKSOURCE_PLL); break;
        default: hal_error_handler(); break;
    }
}

static USBD_StatusTypeDef usb_status(HAL_StatusTypeDef status)
{
    if (status == HAL_OK)
        return USBD_OK;
    return status == HAL_BUSY ? USBD_BUSY : USBD_FAIL;
}

USBD_StatusTypeDef USBD_LL_Init(USBD_HandleTypeDef *dev)
{
    HAL_NVIC_DisableIRQ(USBD_IRQN);
    usb_clock48m_select();
    __HAL_RCC_USB_CLK_ENABLE();
    __HAL_RCC_USB_FORCE_RESET();
    __HAL_RCC_USB_RELEASE_RESET();

    memset(&pcd, 0, sizeof(pcd));
    pcd.Instance = USB;
    pcd.Init.dev_endpoints = USB_EP_COUNT;
    pcd.Init.speed = PCD_SPEED_FULL;
    pcd.Init.ep0_mps = PCD_EP0MPS_64;
    pcd.Init.phy_itface = PCD_PHY_EMBEDDED;
    pcd.pData = dev;
    dev->pData = &pcd;
    dev->dev_speed = USBD_SPEED_FULL;

    /* This version of USBD_Init ignores the return value of USBD_LL_Init. */
    HAL_StatusTypeDef status = HAL_PCD_Init(&pcd);
    if (status != HAL_OK)
        hal_error_handler();
    return usb_status(status);
}

USBD_StatusTypeDef USBD_LL_DeInit(USBD_HandleTypeDef *dev)
{
    HAL_NVIC_DisableIRQ(USBD_IRQN);
    HAL_StatusTypeDef status = HAL_PCD_DeInit(dev->pData);
    __HAL_RCC_USB_CLK_DISABLE();
    HAL_NVIC_ClearPendingIRQ(USBD_IRQN);
    dev->pData = NULL;
    pcd.pData = NULL;
    return usb_status(status);
}

USBD_StatusTypeDef USBD_LL_Start(USBD_HandleTypeDef *dev)
{
    HAL_NVIC_SetPriority(USBD_IRQN, 0, 0);
    HAL_NVIC_ClearPendingIRQ(USBD_IRQN);
    HAL_StatusTypeDef status = HAL_PCD_Start(dev->pData);
    if (status != HAL_OK)
    {
        hal_error_handler();
        return usb_status(status);
    }
    if (!class_ops->sof)
        CLEAR_BIT(USB->CNTR, USB_CNTR_SOFM);
    HAL_NVIC_EnableIRQ(USBD_IRQN);
    return USBD_OK;
}

USBD_StatusTypeDef USBD_LL_Stop(USBD_HandleTypeDef *dev)
{
    HAL_NVIC_DisableIRQ(USBD_IRQN);
    return usb_status(HAL_PCD_Stop(dev->pData));
}

static bool valid_ep(uint8_t address)
{
    return (address & 0x7F) < USB_EP_COUNT;
}

static PCD_EPTypeDef *pcd_endpoint(PCD_HandleTypeDef *handle, uint8_t address)
{
    uint8_t number = address & 0x7F;
    return (address & 0x80) ? &handle->IN_ep[number] : &handle->OUT_ep[number];
}

static USBD_EndpointTypeDef *endpoint(USBD_HandleTypeDef *dev, uint8_t address)
{
    uint8_t number = address & 0x7F;
    return (address & 0x80) ? &dev->ep_in[number] : &dev->ep_out[number];
}

/* Reserve the BTABLE and use one 64-byte PMA slot per active direction. */
static uint16_t pma_offset(PCD_HandleTypeDef *handle, uint8_t address)
{
    uint16_t first = BTABLE_ADDRESS + USB_EP_COUNT * 8;
    for (uint16_t offset = first; offset + USB_FS_MAX_PACKET_SIZE <= USB_PMA_BYTES;
         offset += USB_FS_MAX_PACKET_SIZE)
    {
        uint8_t i;
        for (i = 0; i < USB_EP_COUNT; ++i)
        {
            if ((i != address && handle->OUT_ep[i].pmaadress == offset) ||
                ((i | 0x80) != address && handle->IN_ep[i].pmaadress == offset))
                break;
        }
        if (i == USB_EP_COUNT)
            return offset;
    }
    return 0;
}

USBD_StatusTypeDef USBD_LL_OpenEP(USBD_HandleTypeDef *dev, uint8_t address,
                                uint8_t type, uint16_t size)
{
    PCD_HandleTypeDef *handle = dev->pData;
    if (!handle || !valid_ep(address) || !size || size > USB_FS_MAX_PACKET_SIZE ||
        type == USBD_EP_TYPE_ISOC || type > USBD_EP_TYPE_INTR)
        return USBD_FAIL;
    if ((address & 0x7F) && endpoint(dev, address)->is_used)
        return USBD_BUSY;

    /* Both directions share one endpoint type register on STM32F103. */
    PCD_EPTypeDef *other = pcd_endpoint(handle, address ^ 0x80);
    if (other->maxpacket && other->type != type)
        return USBD_FAIL;

    uint16_t offset = pma_offset(handle, address);
    if (!offset)
        return USBD_FAIL;

    HAL_StatusTypeDef status = HAL_PCDEx_PMAConfig(handle, address, PCD_SNG_BUF, offset);
    if (status != HAL_OK)
        return usb_status(status);

    status = HAL_PCD_EP_Open(handle, address, size, type);
    if (status == HAL_OK)
    {
        PCD_EPTypeDef *ep = pcd_endpoint(handle, address);
        ep->is_stall = 0;
        ep->xfer_buff = NULL;
        *endpoint(dev, address) = (USBD_EndpointTypeDef){.is_used = 1, .maxpacket = size};
    }
    return usb_status(status);
}

USBD_StatusTypeDef USBD_LL_CloseEP(USBD_HandleTypeDef *dev, uint8_t address)
{
    PCD_HandleTypeDef *handle = dev->pData;
    USBD_StatusTypeDef result = USBD_LL_FlushEP(dev, address);
    if (result != USBD_OK)
        return result;

    HAL_StatusTypeDef status = HAL_PCD_EP_Close(handle, address);
    if (status == HAL_OK)
    {
        *pcd_endpoint(handle, address) = (PCD_EPTypeDef){0};
        *endpoint(dev, address) = (USBD_EndpointTypeDef){0};
    }
    return usb_status(status);
}

USBD_StatusTypeDef USBD_LL_FlushEP(USBD_HandleTypeDef *dev, uint8_t address)
{
    if (!dev->pData || !valid_ep(address) || !endpoint(dev, address)->is_used)
        return USBD_FAIL;

    /* The F1 flush routine does not cancel a transfer in packet memory. */
    PCD_HandleTypeDef *handle = dev->pData;
    PCD_EPTypeDef *ep = pcd_endpoint(handle, address);
    HAL_StatusTypeDef status = HAL_PCD_EP_Abort(handle, address);
    if (status != HAL_OK)
        return usb_status(status);

    if (ep->is_in)
        PCD_CLEAR_TX_EP_CTR(handle->Instance, ep->num);
    else
        PCD_CLEAR_RX_EP_CTR(handle->Instance, ep->num);
    ep->xfer_buff = NULL;
    return ep->is_stall ? USBD_LL_StallEP(dev, address) : USBD_OK;
}

USBD_StatusTypeDef USBD_LL_StallEP(USBD_HandleTypeDef *dev, uint8_t address)
{
    return valid_ep(address) ? usb_status(HAL_PCD_EP_SetStall(dev->pData, address)) : USBD_FAIL;
}

USBD_StatusTypeDef USBD_LL_ClearStallEP(USBD_HandleTypeDef *dev, uint8_t address)
{
    PCD_HandleTypeDef *handle = dev->pData;
    if (!handle || !valid_ep(address) || !endpoint(dev, address)->is_used)
        return USBD_FAIL;

    PCD_EPTypeDef *ep = pcd_endpoint(handle, address);
    /* HAL normally makes OUT valid immediately. Wait for the class to
     * provide a new buffer if it still owns the completed packet. */
    if (!ep->is_in && ep->num && !ep->xfer_buff)
    {
        PCD_CLEAR_RX_DTOG(handle->Instance, ep->num);
        PCD_SET_EP_RX_STATUS(handle->Instance, ep->num, USB_EP_RX_NAK);
        ep->is_stall = 0;
        return USBD_OK;
    }

    HAL_StatusTypeDef status = HAL_PCD_EP_ClrStall(handle, address);
    /* Clearing an IN halt leaves TX at NAK even with a packet in PMA. */
    if (status == HAL_OK && ep->is_in && ep->num && ep->xfer_buff)
        PCD_SET_EP_TX_STATUS(handle->Instance, ep->num, USB_EP_TX_VALID);
    return usb_status(status);
}

uint8_t USBD_LL_IsStallEP(USBD_HandleTypeDef *dev, uint8_t address)
{
    PCD_HandleTypeDef *handle = dev->pData;
    if (!handle || !valid_ep(address))
        return 0;
    return pcd_endpoint(handle, address)->is_stall;
}

USBD_StatusTypeDef USBD_LL_SetUSBAddress(USBD_HandleTypeDef *dev, uint8_t address)
{
    return usb_status(HAL_PCD_SetAddress(dev->pData, address));
}

USBD_StatusTypeDef USBD_LL_Transmit(USBD_HandleTypeDef *dev, uint8_t address,
                                  uint8_t *data, uint16_t size)
{
    uint8_t number = address & 0x7F;
    if (!dev->pData || !valid_ep(address) || !dev->ep_in[number].is_used || (!data && size))
        return USBD_FAIL;
    if (number)
    {
        PCD_EPTypeDef *ep = pcd_endpoint(dev->pData, address);
        if (!(address & 0x80) || ep->is_stall || size > ep->maxpacket)
            return USBD_FAIL;
        if (ep->xfer_buff)
            return USBD_BUSY;
    }

    /* USB_WritePMA reads pairs of bytes even for an odd final packet.
     * EP0 continuation is managed by the core, so only pad the last packet. */
    static uint8_t padded[USB_FS_MAX_PACKET_SIZE];
    if (!size)
        data = padded;
    else if ((size & 1) && size <= dev->ep_in[number].maxpacket && size < sizeof(padded))
    {
        memcpy(padded, data, size);
        padded[size] = 0;
        data = padded;
    }
    return usb_status(HAL_PCD_EP_Transmit(dev->pData, address, data, size));
}

USBD_StatusTypeDef USBD_LL_PrepareReceive(USBD_HandleTypeDef *dev, uint8_t address,
                                        uint8_t *data, uint16_t size)
{
    if (!dev->pData || address >= USB_EP_COUNT || !dev->ep_out[address].is_used || (!data && size))
        return USBD_FAIL;
    if (address)
    {
        PCD_EPTypeDef *ep = pcd_endpoint(dev->pData, address);
        if (ep->is_stall || size != ep->maxpacket)
            return USBD_FAIL;
        if (ep->xfer_buff)
            return USBD_BUSY;
    }
    else if (size)
    {
        ep0_destination = data;
        data = ep0_packet;
    }
    return usb_status(HAL_PCD_EP_Receive(dev->pData, address, data, size));
}

uint32_t USBD_LL_GetRxDataSize(USBD_HandleTypeDef *dev, uint8_t address)
{
    return dev->pData && address < USB_EP_COUNT ? HAL_PCD_EP_GetRxCount(dev->pData, address) : 0;
}

void USBD_LL_Delay(uint32_t delay)
{
    HAL_Delay(delay);
}

/* Peripheral controller callbacks run in the USB interrupt. */
void HAL_PCD_SetupStageCallback(PCD_HandleTypeDef *handle)
{
    USBD_HandleTypeDef *dev = handle->pData;
    uint8_t *packet = (uint8_t *)handle->Setup;
    ep0_destination = NULL;
    handle->OUT_ep[0].xfer_buff = NULL;
    handle->OUT_ep[0].is_stall = 0;
    handle->IN_ep[0].is_stall = 0;

    /* ST indexes endpoint arrays with wIndex before calling the LL driver. */
    if ((packet[0] & 0x1F) == USB_REQ_RECIPIENT_ENDPOINT &&
        (packet[0] & USB_REQ_TYPE_MASK) == USB_REQ_TYPE_STANDARD &&
        (!valid_ep(packet[4]) || packet[5] != 0 || !endpoint(dev, packet[4])->is_used))
    {
        USBD_CtlError(dev, &dev->request);
        return;
    }
    USBD_LL_SetupStage(dev, packet);
}

void HAL_PCD_DataOutStageCallback(PCD_HandleTypeDef *handle, uint8_t number)
{
    USBD_HandleTypeDef *dev = handle->pData;
    uint8_t *next = handle->OUT_ep[number].xfer_buff;
    handle->OUT_ep[number].xfer_buff = NULL;
    if (number == 0 && dev->ep0_state == USBD_EP0_DATA_OUT)
    {
        USBD_EndpointTypeDef *ep = &dev->ep_out[0];
        uint32_t count = HAL_PCD_EP_GetRxCount(handle, 0);
        if (!ep0_destination || count != MIN(ep->rem_length, ep->maxpacket))
        {
            USBD_CtlError(dev, &dev->request);
            return;
        }
        memcpy(ep0_destination, ep0_packet, count);
        next = ep0_destination + count;
        ep0_destination = NULL;
    }
    USBD_LL_DataOutStage(dev, number, next);
}

void HAL_PCD_DataInStageCallback(PCD_HandleTypeDef *handle, uint8_t number)
{
    uint8_t *next = handle->IN_ep[number].xfer_buff;
    handle->IN_ep[number].xfer_buff = NULL;
    USBD_LL_DataInStage(handle->pData, number, next);
}

void HAL_PCD_ResetCallback(PCD_HandleTypeDef *handle)
{
    USBD_HandleTypeDef *dev = handle->pData;
    ep0_destination = NULL;
    dev->dev_address = 0;
    USBD_LL_SetSpeed(dev, USBD_SPEED_FULL);
    USBD_LL_Reset(dev);
}

void HAL_PCD_SuspendCallback(PCD_HandleTypeDef *handle)
{
    USBD_HandleTypeDef *dev = handle->pData;
    if (dev->dev_state != USBD_STATE_SUSPENDED)
    {
        USBD_LL_Suspend(dev);
        if (class_ops->suspend)
            class_ops->suspend();
    }
}

void HAL_PCD_ResumeCallback(PCD_HandleTypeDef *handle)
{
    USBD_HandleTypeDef *dev = handle->pData;
    if (dev->dev_state == USBD_STATE_SUSPENDED)
    {
        USBD_LL_Resume(dev);
        if (class_ops->resume)
            class_ops->resume();
    }
}

void HAL_PCD_SOFCallback(PCD_HandleTypeDef *handle)
{
    USBD_LL_SOF(handle->pData);
}

void HAL_PCD_ConnectCallback(PCD_HandleTypeDef *handle)
{
    USBD_LL_DevConnected(handle->pData);
}

void HAL_PCD_DisconnectCallback(PCD_HandleTypeDef *handle)
{
    USBD_LL_DevDisconnected(handle->pData);
}

void USB_LP_CAN1_RX0_IRQHandler(void)
{
    HAL_PCD_IRQHandler(&pcd);
}

/* Device class, descriptors and public HAL interface. */
static USBD_HandleTypeDef core;

/* The ST request handler writes bDescriptorType into the configuration. */
static uint8_t config_buffer[256];

static uint8_t class_init(USBD_HandleTypeDef *dev, uint8_t cfgidx)
{
    (void)cfgidx;
    /* USBD_LL_Reset calls DeInit only when pClassData is set. */
    dev->pClassData = dev->pClass;
    class_ops->configure();
    if (dev->ep0_state == USBD_EP0_STALL)
    {
        dev->pClassData = NULL;
        dev->dev_config = 0;
        dev->dev_state = USBD_STATE_ADDRESSED;
        return USBD_FAIL;
    }
    return USBD_OK;
}

static uint8_t class_deinit(USBD_HandleTypeDef *dev, uint8_t cfgidx)
{
    (void)cfgidx;
    if (dev->pClassData)
    {
        dev->pClassData = NULL;
        dev->dev_remote_wakeup = 0;
        class_ops->reset();
    }
    return USBD_OK;
}

static uint8_t class_setup(USBD_HandleTypeDef *dev, USBD_SetupReqTypedef *s)
{
    usbd_setup_pkt_t req = {s->bmRequest, s->bRequest, s->wValue, s->wIndex, s->wLength};
    if (usbd_is_configured() && class_ops->setup(&req))
        return USBD_OK;

    USBD_CtlError(dev, s);
    return USBD_FAIL;
}

static uint8_t class_sof(USBD_HandleTypeDef *dev)
{
    (void)dev;
    if (class_ops->sof)
        class_ops->sof();
    return USBD_OK;
}

static uint8_t class_control_in(USBD_HandleTypeDef *dev)
{
    if (class_ops->control_in && (dev->request.bmRequest & USB_REQ_TYPE_MASK))
        class_ops->control_in();
    return USBD_OK;
}

static uint8_t class_control_out(USBD_HandleTypeDef *dev)
{
    class_ops->control_out((uint16_t)USBD_GetRxCount(dev, 0));
    return USBD_OK;
}

static uint8_t class_data_in(USBD_HandleTypeDef *dev, uint8_t number)
{
    (void)dev;
    class_ops->data_in(number | 0x80);
    return USBD_OK;
}

static uint8_t class_data_out(USBD_HandleTypeDef *dev, uint8_t number)
{
    class_ops->data_out(number, (uint16_t)USBD_GetRxCount(dev, number));
    return USBD_OK;
}

static uint8_t *descriptor(const uint8_t *bytes, uint16_t size, uint16_t *length)
{
    if (!bytes || size < 2)
    {
        *length = 0;
        USBD_CtlError(&core, &core.request);
        return NULL;
    }
    *length = size;
    return (uint8_t *)bytes;
}

static uint8_t *device_desc(USBD_SpeedTypeDef speed, uint16_t *length)
{
    (void)speed;
    return descriptor(descriptors->device, descriptors->device_size, length);
}

static uint8_t *config_desc(uint16_t *length)
{
    *length = descriptors->config_size;
    return config_buffer;
}

static uint8_t *string_desc(USBD_SpeedTypeDef speed, uint16_t *length)
{
    (void)speed;
    const uint8_t *bytes = descriptors->string((uint8_t)core.request.wValue);
    return descriptor(bytes, bytes ? bytes[0] : 0, length);
}

static USBD_ClassTypeDef class_handlers =
{
    .Init = class_init,
    .DeInit = class_deinit,
    .Setup = class_setup,
    .SOF = class_sof,
    .EP0_TxSent = class_control_in,
    .EP0_RxReady = class_control_out,
    .DataIn = class_data_in,
    .DataOut = class_data_out,
    .GetFSConfigDescriptor = config_desc
};

static USBD_DescriptorsTypeDef desc_handlers =
{
    .GetDeviceDescriptor = device_desc,
    .GetLangIDStrDescriptor = string_desc,
    .GetManufacturerStrDescriptor = string_desc,
    .GetProductStrDescriptor = string_desc,
    .GetSerialStrDescriptor = string_desc,
    .GetConfigurationStrDescriptor = string_desc,
    .GetInterfaceStrDescriptor = string_desc
};

void usbd_bus_init(const usbd_class_ops_t *ops, const usbd_desc_table_t *desc)
{
    if (!ops || !ops->configure || !ops->reset || !ops->setup || !ops->control_out ||
        !ops->data_in || !ops->data_out || !desc || !desc->device || !desc->string ||
        desc->device_size < USB_LEN_DEV_DESC || !desc->config ||
        desc->config_size < USB_LEN_CFG_DESC || desc->config_size > sizeof(config_buffer))
    {
        hal_error_handler();
        return;
    }

    usbd_bus_deinit();
    class_ops = ops;
    descriptors = desc;
    memcpy(config_buffer, desc->config, desc->config_size);
    usbd_bus_connect();
}

void usbd_bus_deinit(void)
{
    usbd_bus_disconnect();
    class_ops = NULL;
    descriptors = NULL;
}

void usbd_bus_connect(void)
{
    if (!class_ops || core.pClass)
        return;

    if (USBD_Init(&core, &desc_handlers, 0) != USBD_OK ||
        USBD_RegisterClass(&core, &class_handlers) != USBD_OK ||
        USBD_Start(&core) != USBD_OK)
        hal_error_handler();
}

void usbd_bus_disconnect(void)
{
    if (!core.pClass)
        return;

    /* Physical detach requires a board implementation of HAL_PCDEx_SetConnectionState. */
    HAL_NVIC_DisableIRQ(USBD_IRQN);
    USBD_DeInit(&core);
    memset(&core, 0, sizeof(core));
    ep0_destination = NULL;
}

bool usbd_is_configured(void)
{
    const volatile USBD_HandleTypeDef *dev = &core;
    return dev->dev_state == USBD_STATE_CONFIGURED;
}

bool usbd_is_suspended(void)
{
    const volatile USBD_HandleTypeDef *dev = &core;
    return dev->dev_state == USBD_STATE_SUSPENDED;
}

usbd_speed_t usbd_get_speed(void)
{
    return USBD_SPEED_TYPE_FULL;
}

usbd_trans_status_t usbd_bus_remote_wakeup(void)
{
    /* Remote wakeup is not enabled in the current device configuration. */
    return USBD_TRANS_ERROR;
}

static bool data_endpoint(uint8_t address)
{
    return core.pClass && valid_ep(address) && (address & 0x7F) && endpoint(&core, address)->is_used;
}

static usbd_trans_status_t transfer_status(USBD_StatusTypeDef status)
{
    if (status == USBD_OK)
        return USBD_TRANS_OK;
    return status == USBD_BUSY ? USBD_TRANS_BUSY : USBD_TRANS_ERROR;
}

usbd_trans_status_t usbd_ep_open(uint8_t address, trans_ep_type_t type, uint16_t size)
{
    if (!usbd_is_configured() || !(address & 0x7F) ||
        (type != TRANS_EP_TYPE_BULK && type != TRANS_EP_TYPE_INTERRUPT) ||
        (!(address & 0x80) && (size & 1)))
        return USBD_TRANS_ERROR;

    return transfer_status(USBD_LL_OpenEP(&core, address, (uint8_t)type, size));
}

void usbd_ep_close(uint8_t address)
{
    if (address & 0x7F)
        USBD_LL_CloseEP(&core, address);
}

usbd_trans_status_t usbd_ep_write(uint8_t address, uint8_t *data, uint16_t length)
{
    if (!usbd_is_configured() || !(address & 0x7F))
        return USBD_TRANS_ERROR;

    return transfer_status(USBD_LL_Transmit(&core, address, data, length));
}

usbd_trans_status_t usbd_ep_read(uint8_t address, uint8_t *data, uint16_t size)
{
    if (!usbd_is_configured() || !address)
        return USBD_TRANS_ERROR;

    return transfer_status(USBD_LL_PrepareReceive(&core, address, data, size));
}

void usbd_ep_stall(uint8_t address)
{
    if (data_endpoint(address))
        USBD_LL_StallEP(&core, address);
}

void usbd_ep_clear_stall(uint8_t address)
{
    if (usbd_ep_is_stalled(address))
        USBD_LL_ClearStallEP(&core, address);
}

bool usbd_ep_is_stalled(uint8_t address)
{
    return data_endpoint(address) && USBD_LL_IsStallEP(&core, address);
}

void usbd_ep_flush(uint8_t address)
{
    if (address & 0x7F)
        USBD_LL_FlushEP(&core, address);
}

usbd_trans_status_t usbd_ctrl_write(uint8_t *data, uint16_t length)
{
    if (core.ep0_state != USBD_EP0_SETUP || !(core.request.bmRequest & 0x80) ||
        !core.request.wLength || !data || !length || length > sizeof(ep0_packet))
        return USBD_TRANS_ERROR;

    return transfer_status(USBD_CtlSendData(&core, data, MIN(length, core.request.wLength)));
}

usbd_trans_status_t usbd_ctrl_read(uint8_t *data, uint16_t length)
{
    if (core.ep0_state != USBD_EP0_SETUP || (core.request.bmRequest & 0x80) ||
        !data || !length || length != core.request.wLength || length > sizeof(ep0_packet))
        return USBD_TRANS_ERROR;

    return transfer_status(USBD_CtlPrepareRx(&core, data, length));
}

void usbd_ctrl_stall(void)
{
    if (!core.pClass)
        return;

    ep0_destination = NULL;
    core.ep0_state = USBD_EP0_STALL;
    USBD_CtlError(&core, &core.request);
}

void usbd_gen_serial(char serial[12])
{
    const uint32_t words[] = { HAL_GetUIDw0() + HAL_GetUIDw2(), HAL_GetUIDw1() };
    for (unsigned i = 0; i < 12; ++i)
    {
        unsigned shift = 28 - 4 * (i % 8);
        serial[i] = "0123456789ABCDEF"[(words[i / 8] >> shift) & 15];
    }
}
