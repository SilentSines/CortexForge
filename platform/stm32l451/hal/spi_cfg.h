#ifndef SPI_CFG_H
#define SPI_CFG_H

#define SPI1_EN 1
#define SPI2_EN 0
#define SPI3_EN 0

/********SPI1 SCK PIN SEL********/
// #define SPI1_SCK_PIN    GPIO_PA1
#define SPI1_SCK_PIN    GPIO_PA5
// #define SPI1_SCK_PIN    GPIO_PB3
// #define SPI1_SCK_PIN    GPIO_PE13
/********************************/

/********SPI1 MISO PIN SEL********/
// #define SPI1_MISO_PIN   GPIO_PA6
// #define SPI1_MISO_PIN   GPIO_PA11
// #define SPI1_MISO_PIN   GPIO_PB4
// #define SPI1_MISO_PIN   GPIO_PE14
#define SPI1_MISO_PIN   GPIO_PIN_UNUSED
/********************************/

/********SPI1 MOSI PIN SEL********/
#define SPI1_MOSI_PIN   GPIO_PA7
// #define SPI1_MOSI_PIN   GPIO_PA12
// #define SPI1_MOSI_PIN   GPIO_PB5
// #define SPI1_MOSI_PIN   GPIO_PE15
/********************************/

/********SPI1 DMA TX SEL********/
#define SPI1_DMA_TX_EN  1
#define SPI1_DMA_TX_IRQ_PRIORITY 10

#define SPI1_DMA_TX_CH          DMA1_Channel3
#define SPI1_DMA_TX_REQ         DMA_REQUEST_1
#define SPI1_DMA_TX_IRQ         DMA1_Channel3_IRQn
#define SPI1_DMA_TX_IRQHANDLER  DMA1_Channel3_IRQHandler
/********************************/

/********SPI1 DMA RX SEL********/
#define SPI1_DMA_RX_EN  0
#define SPI1_DMA_RX_IRQ_PRIORITY 10

#define SPI1_DMA_RX_CH          DMA1_Channel2
#define SPI1_DMA_RX_REQ         DMA_REQUEST_1
#define SPI1_DMA_RX_IRQ         DMA1_Channel2_IRQn
#define SPI1_DMA_RX_IRQHANDLER  DMA1_Channel2_IRQHandler
/********************************/

/********SPI2 SCK PIN SEL********/
#define SPI2_SCK_PIN    GPIO_PB13
// #define SPI2_SCK_PIN    GPIO_PB10
// #define SPI2_SCK_PIN    GPIO_PD1
/********************************/

/********SPI2 MISO PIN SEL********/
#define SPI2_MISO_PIN   GPIO_PB14
// #define SPI2_MISO_PIN   GPIO_PB2
// #define SPI2_MISO_PIN   GPIO_PC2
// #define SPI2_MISO_PIN   GPIO_PIN_UNUSED
/********************************/

/********SPI2 MOSI PIN SEL********/
#define SPI2_MOSI_PIN   GPIO_PB15
// #define SPI2_MOSI_PIN   GPIO_PC1
// #define SPI2_MOSI_PIN   GPIO_PC3
/********************************/

/********SPI2 DMA TX SEL********/
#define SPI2_DMA_TX_EN  0
#define SPI2_DMA_TX_IRQ_PRIORITY 10

#define SPI2_DMA_TX_CH          DMA1_Channel5
#define SPI2_DMA_TX_REQ         DMA_REQUEST_1
#define SPI2_DMA_TX_IRQ         DMA1_Channel5_IRQn
#define SPI2_DMA_TX_IRQHANDLER  DMA1_Channel5_IRQHandler
/********************************/

/********SPI2 DMA RX SEL********/
#define SPI2_DMA_RX_EN  0
#define SPI2_DMA_RX_IRQ_PRIORITY 10

#define SPI2_DMA_RX_CH          DMA1_Channel4
#define SPI2_DMA_RX_REQ         DMA_REQUEST_1
#define SPI2_DMA_RX_IRQ         DMA1_Channel4_IRQn
#define SPI2_DMA_RX_IRQHANDLER  DMA1_Channel4_IRQHandler
/********************************/

/********SPI3 SCK PIN SEL********/
#define SPI3_SCK_PIN    GPIO_PB3
// #define SPI3_SCK_PIN    GPIO_PC10
/********************************/

/********SPI3 MISO PIN SEL********/
#define SPI3_MISO_PIN   GPIO_PB4
// #define SPI3_MISO_PIN   GPIO_PC11
// #define SPI3_MISO_PIN   GPIO_PIN_UNUSED
/********************************/

/********SPI3 MOSI PIN SEL********/
#define SPI3_MOSI_PIN   GPIO_PB5
// #define SPI3_MOSI_PIN   GPIO_PC12
/********************************/

/********SPI3 DMA TX SEL********/
#define SPI3_DMA_TX_EN  0
#define SPI3_DMA_TX_IRQ_PRIORITY 10

#define SPI3_DMA_TX_CH          DMA1_Channel2
#define SPI3_DMA_TX_REQ         DMA_REQUEST_1
#define SPI3_DMA_TX_IRQ         DMA1_Channel2_IRQn
#define SPI3_DMA_TX_IRQHANDLER  DMA1_Channel2_IRQHandler
/********************************/

/********SPI3 DMA RX SEL********/
#define SPI3_DMA_RX_EN  0
#define SPI3_DMA_RX_IRQ_PRIORITY 10

#define SPI3_DMA_RX_CH          DMA1_Channel1
#define SPI3_DMA_RX_REQ         DMA_REQUEST_1
#define SPI3_DMA_RX_IRQ         DMA1_Channel1_IRQn
#define SPI3_DMA_RX_IRQHANDLER  DMA1_Channel1_IRQHandler
/********************************/

typedef struct
{
    uint32_t cpol;
    uint32_t cpha;
} spi_mode_t;

typedef struct
{
    SPI_HandleTypeDef handle;
    DMA_HandleTypeDef *hdma_tx;
    DMA_HandleTypeDef *hdma_rx;
    cb_t func;
} spi_drv_t;

#endif
