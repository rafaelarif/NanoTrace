 #ifndef FW_TRANSPORT_UART_DMA_H
 #define FW_TRANSPORT_UART_DMA_H

 #include <stdint.h>
 #include <stddef.h>

 /**
  * UART + DMA transport for sending the logger ring buffer
  * to a host machine with near-zero CPU overhead.
  *
  * This header assumes STM32 HAL-style types (`UART_HandleTypeDef`,
  * `DMA_HandleTypeDef`). You can adapt it if you use LL or bare metal.
  */

 #include "stm32f4xx_hal.h" /* Adjust for your STM32 family */

 #ifdef __cplusplus
 extern "C" {
 #endif

 /**
  * Initialize UART/DMA transport.
  *
  * - huart: UART handle configured at desired baud rate
  * - buffer: pointer to same memory backing the logger ring buffer
  * - buffer_size: size of the buffer in bytes
  *
  * This sets up DMA in circular mode so that the UART continuously streams
  * out the contents of the ring buffer.
  */
 void fw_transport_uart_dma_init(UART_HandleTypeDef *huart,
                                 uint8_t *buffer,
                                 size_t buffer_size);

 /**
  * Optional: call periodically if you want to manage DMA transfers
  * in discrete chunks instead of continuous circular mode.
  *
  * In the simplest setup (continuous circular DMA), you don't need this.
  */
 void fw_transport_uart_dma_kick(void);

 #ifdef __cplusplus
 }
 #endif

 #endif /* FW_TRANSPORT_UART_DMA_H */

