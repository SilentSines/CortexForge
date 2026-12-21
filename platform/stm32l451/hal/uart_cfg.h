#ifndef UART_CFG_H
#define UART_CFG_H

#define UART1_EN 1 /* USART1 */
#define UART2_EN 0 /* USART2 */
#define UART3_EN 0 /* USART3 */
#define UART4_EN 0 /* UART4 */

#define STDIO_UART UART_UNIT_1 // printf fun

/****************UART1 CONFIG****************/
#define UART1_TX_BUF_SIZE	512
#define UART1_RX_BUF_SIZE	512

/********UART1 TX PIN SEL********/
#define UART1_TX_PIN    GPIO_PA9
// #define UART1_TX_PIN    GPIO_PB6
/********************************/

/********UART1 RX PIN SEL********/
#define UART1_RX_PIN    GPIO_PA10
// #define UART1_RX_PIN    GPIO_PB7
/********************************/
/********************************/

/****************UART2 CONFIG****************/
#define UART2_TX_BUF_SIZE	512
#define UART2_RX_BUF_SIZE	512

/********UART2 TX PIN SEL********/
#define UART2_TX_PIN    GPIO_PA2
// #define UART2_TX_PIN    GPIO_PD5
/********************************/

/********UART2 RX PIN SEL********/
#define UART2_RX_PIN    GPIO_PA3
// #define UART2_RX_PIN    GPIO_PD6
/********************************/
/********************************/

/****************UART3 CONFIG****************/
#define UART3_TX_BUF_SIZE	512
#define UART3_RX_BUF_SIZE	512

/********UART3 TX PIN SEL********/
#define UART3_TX_PIN    GPIO_PB10
// #define UART3_TX_PIN    GPIO_PC4
// #define UART3_TX_PIN    GPIO_PC10
// #define UART3_TX_PIN    GPIO_PD8
/********************************/

/********UART3 RX PIN SEL********/
#define UART3_RX_PIN    GPIO_PB11
// #define UART3_RX_PIN    GPIO_PC5
// #define UART3_RX_PIN    GPIO_PC11
// #define UART3_RX_PIN    GPIO_PD9
/********************************/
/********************************/

/****************UART4 CONFIG****************/
#define UART4_TX_BUF_SIZE	512
#define UART4_RX_BUF_SIZE	512

/********UART4 TX PIN SEL********/
#define UART4_TX_PIN    GPIO_PA0
// #define UART4_TX_PIN    GPIO_PC10
/********************************/

/********UART4 RX PIN SEL********/
#define UART4_RX_PIN    GPIO_PA1
// #define UART4_RX_PIN    GPIO_PC11
/********************************/
/********************************/

typedef struct
{
	USART_TypeDef *instance;
	IRQn_Type irq;
	uint8_t *tx_ring_buf;					
	uint8_t *rx_ring_buf;
	uint32_t tx_buf_size;
	uint32_t rx_buf_size;					 			 
	__IO uint32_t tx_write;
	__IO uint32_t tx_read;	
 	__IO uint32_t tx_count; 
	__IO uint32_t rx_write; 
	__IO uint32_t rx_read;
	__IO uint32_t rx_count; 
	__IO bool busy;								
} uart_drv_t;

#endif
