 #include "stm32f4_dwt_timestamp.h"

 #include "logger.h"

 void fw_dwt_timestamp_init(void) {
     CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
     DWT->CYCCNT = 0U;
     DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
 }

 /**
  * Override the weak timestamp provider in logger.c for STM32F4.
  */
 uint32_t fw_log_get_timestamp(void) {
     return DWT->CYCCNT;
 }

