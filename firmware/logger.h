 #ifndef FW_LOGGER_H
 #define FW_LOGGER_H

 #include <stdint.h>
 #include <stddef.h>

 /**
  * Simple zero-copy event logger for STM32 using a ring buffer.
  *
  * Design goals:
  * - O(1) logging (no printf, no dynamic allocation)
  * - Fixed-size ring buffer in RAM
  * - Transport events over UART using DMA
  *
  * This header is MCU-agnostic except for the timestamp helper,
  * which you can adapt to your timer/DWT setup.
  */

 #ifdef __cplusplus
 extern "C" {
 #endif

 /**
  * One binary trace record as written into the ring buffer.
  *
  * Total size: 12 bytes
  *
  *  - id:        user-defined event code (e.g. 1 = FUNC_X_BEGIN, 2 = FUNC_X_END)
  *  - flags:     reserved for future use (e.g. severity, category)
  *  - reserved:  padding / alignment
  *  - timestamp: free-running timestamp (e.g. DWT cycle counter or timer ticks)
  *  - payload:   arbitrary 32-bit value (e.g. argument, duration, state)
  */
 typedef struct __attribute__((packed)) {
     uint8_t  id;
     uint8_t  flags;
     uint16_t reserved;
     uint32_t timestamp;
     uint32_t payload;
 } fw_log_record_t;

 /**
  * Initializes the logger ring buffer.
  *
  * - buffer:      pointer to user-provided memory
  * - buffer_size: size in bytes, must be a multiple of sizeof(fw_log_record_t)
  */
 void fw_logger_init(uint8_t *buffer, size_t buffer_size);

 /**
  * Log a single event in O(1).
  *
  * - id:      user-defined event id
  * - payload: optional 32-bit payload
  *
  * The logger automatically stamps each event with a timestamp.
  * If the buffer is full, the oldest events are overwritten (ring buffer).
  */
 void fw_log_event(uint8_t id, uint32_t payload);

 /**
  * Optionally expose a raw "write already-packed record" primitive.
  */
 void fw_log_record(const fw_log_record_t *rec);

 /**
  * Returns the current timestamp used in records.
  * Default implementation is weak; override in your project
  * to hook up a hardware timer or DWT cycle counter.
  */
 uint32_t fw_log_get_timestamp(void);

 #ifdef __cplusplus
 }
 #endif

 #endif /* FW_LOGGER_H */

