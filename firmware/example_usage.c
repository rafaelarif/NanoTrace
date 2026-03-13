 #include "logger.h"
 #include "transport_uart_dma.h"
 #include "stm32f4_dwt_timestamp.h"

 #include "stm32f4xx_hal.h"

 static uint8_t g_log_buffer[2048] __attribute__((aligned(4)));

 enum {
     EVT_MYFUNC_BEGIN = 1,
     EVT_MYFUNC_END   = 2,
 };

 void MyFunction(void) {
     uint32_t t_start = fw_log_get_timestamp();
     fw_log_event(EVT_MYFUNC_BEGIN, 0U);

     for (volatile uint32_t i = 0; i < 100000U; ++i) {
     }

     uint32_t t_end = fw_log_get_timestamp();
     fw_log_event(EVT_MYFUNC_END, t_end - t_start);
 }

 void App_TraceInit(UART_HandleTypeDef *huart) {
     fw_dwt_timestamp_init();
     fw_logger_init(g_log_buffer, sizeof(g_log_buffer));
     fw_transport_uart_dma_init(huart, g_log_buffer, sizeof(g_log_buffer));
 }

