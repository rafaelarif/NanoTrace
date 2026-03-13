 #include "transport_uart_dma.h"
 #include "logger.h"

 /**
  * This is a minimal example of using STM32 HAL UART + DMA to stream out
  * the logger's ring buffer.
  *
  * There are two common patterns:
  *  1. Continuous circular DMA: UART TX DMA runs forever over the ring buffer.
  *  2. Chunked transfers: CPU periodically starts DMA for the new data region.
  *
  * For true "zero overhead", pattern 1 is attractive but requires the host
  * to cope with a continuous stream that may include overwritten data.
  *
  * Below we show a simple continuous circular DMA configuration.
  */

 static UART_HandleTypeDef *g_huart = NULL;

 void fw_transport_uart_dma_init(UART_HandleTypeDef *huart,
                                 uint8_t *buffer,
                                 size_t buffer_size) {
     if (huart == NULL || buffer == NULL || buffer_size == 0U) {
         return;
     }

     g_huart = huart;

     /**
      * STM32F446RE / STM32F4 HAL note:
      * - To continuously stream the buffer with near-zero CPU overhead, the
      *   UART TX DMA must be configured in CIRCULAR mode.
      * - CubeMX often sets TX DMA to NORMAL by default.
      *
      * We force hdmatx->Init.Mode to DMA_CIRCULAR if available.
      */
     if (g_huart->hdmatx != NULL) {
         if (g_huart->hdmatx->Init.Mode != DMA_CIRCULAR) {
             g_huart->hdmatx->Init.Mode = DMA_CIRCULAR;
             (void)HAL_DMA_Init(g_huart->hdmatx);
         }
     }

     /**
      * HAL uses a 16-bit transfer length for many UART DMA paths.
      * Our default 2KB buffer is safe, but clamp defensively.
      */
     uint16_t len = (buffer_size > 0xFFFFU) ? 0xFFFFU : (uint16_t)buffer_size;
     (void)HAL_UART_Transmit_DMA(g_huart, buffer, len);
 }

 void fw_transport_uart_dma_kick(void) {
     (void)g_huart;
 }

