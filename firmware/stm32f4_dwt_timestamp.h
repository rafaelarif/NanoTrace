#ifndef STM32F4_DWT_TIMESTAMP_H
#define STM32F4_DWT_TIMESTAMP_H

#include <stdint.h>

#include "stm32f4xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Enables the ARM DWT cycle counter (CYCCNT) on Cortex-M4 (STM32F4).
 *
 * Call once early at boot (after clocks are set).
 */
void fw_dwt_timestamp_init(void);

/**
 * Returns current cycle count.
 *
 * Convenience helper if you want to read cycles directly.
 */
static inline uint32_t fw_dwt_cycles(void) {
    return DWT->CYCCNT;
}

#ifdef __cplusplus
}
#endif

#endif /* STM32F4_DWT_TIMESTAMP_H */

