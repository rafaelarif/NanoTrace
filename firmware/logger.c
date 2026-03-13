 #include "logger.h"

 #include <string.h>

 /**
  * Configuration
  */

 #ifndef FW_LOGGER_BUFFER_SIZE
 #define FW_LOGGER_BUFFER_SIZE (2048U)
 #endif

 /**
  * Internal ring buffer state.
  *
  * We keep indices in units of "records", not bytes.
  */

 typedef struct {
     fw_log_record_t *records;
     uint32_t         capacity;   /* number of records */
     volatile uint32_t head;      /* next write index (monotonic, wrap via modulo) */
     volatile uint32_t tail;      /* oldest record index (for potential readers)   */
 } fw_logger_state_t;

 static fw_logger_state_t g_logger;

 /**
  * Weak timestamp implementation.
  * Override this function in your project to plug in a real timer.
  */
 __attribute__((weak)) uint32_t fw_log_get_timestamp(void) {
     static volatile uint32_t fake_ticks = 0;
     return ++fake_ticks;
 }

 void fw_logger_init(uint8_t *buffer, size_t buffer_size) {
     if (buffer == NULL) {
         return;
     }

     const size_t rec_size = sizeof(fw_log_record_t);
     size_t capacity = buffer_size / rec_size;
     if (capacity == 0U) {
         return;
     }

     g_logger.records  = (fw_log_record_t *)buffer;
     g_logger.capacity = (uint32_t)capacity;
     g_logger.head     = 0U;
     g_logger.tail     = 0U;
 }

 static inline void fw_logger_write_internal(const fw_log_record_t *rec) {
     if (g_logger.records == NULL || g_logger.capacity == 0U) {
         return;
     }

     uint32_t head = g_logger.head;
     uint32_t idx  = head % g_logger.capacity;

     g_logger.records[idx] = *rec;

     g_logger.head = head + 1U;

     if ((g_logger.head - g_logger.tail) > g_logger.capacity) {
         g_logger.tail = g_logger.head - g_logger.capacity;
     }
 }

 void fw_log_record(const fw_log_record_t *rec) {
     if (rec == NULL) {
         return;
     }
     fw_logger_write_internal(rec);
 }

 void fw_log_event(uint8_t id, uint32_t payload) {
     fw_log_record_t rec;
     rec.id        = id;
     rec.flags     = 0U;
     rec.reserved  = 0U;
     rec.timestamp = fw_log_get_timestamp();
     rec.payload   = payload;

     fw_logger_write_internal(&rec);
 }

