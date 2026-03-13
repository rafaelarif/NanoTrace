## NanoTrace — firmware introspection for STM32 (UART + DMA)

NanoTrace is a tiny **firmware introspection library** for STM32 MCUs that logs fixed-size binary events into a **RAM ring buffer** in **O(1)** and streams them to a host machine via **UART TX DMA**. A Python host tool reassembles the binary stream into **human-readable logs** or **Chrome Trace** JSON.

This repo is currently tailored for **STM32F446RE** (Cortex‑M4F) using the **DWT cycle counter** (`DWT->CYCCNT`) as the timestamp source.

---

## What you get

- **Firmware**
  - `firmware/logger.[ch]`: fixed-size ring buffer + O(1) `fw_log_event(id, payload)`
  - `firmware/stm32f4_dwt_timestamp.[ch]`: enables DWT and overrides `fw_log_get_timestamp()` to return cycle count
  - `firmware/transport_uart_dma.[ch]`: UART TX DMA streaming helper (forces DMA circular mode)
  - `firmware/example_usage.c`: minimal example showing function timing
- **Host**
  - `host/trace_host.py`: reads raw binary records over serial; outputs text or Chrome Trace JSON

---

## Binary protocol (UART stream)

Each record is **12 bytes**, little-endian:

- `uint8  id`
- `uint8  flags` (reserved)
- `uint16 reserved`
- `uint32 timestamp` (STM32F446RE: DWT cycle count)
- `uint32 payload` (user-defined; for timing we use duration in cycles)

Python unpacks it as `struct.Struct("<BBHII")`.

---

## Firmware integration (STM32F446RE / HAL)

### 1) Add the sources

Copy or add these files into your STM32 project build:

- `firmware/logger.c`
- `firmware/transport_uart_dma.c`
- `firmware/stm32f4_dwt_timestamp.c`

and include paths for `firmware/`.

### 2) Provide a 2KB buffer (or any fixed size)

You allocate the capture area in RAM (example uses 2KB):

- `static uint8_t g_log_buffer[2048] __attribute__((aligned(4)));`

### 3) Enable DWT timestamping

Call once after clocks are configured:

- `fw_dwt_timestamp_init();`

This enables `DWT->CYCCNT` and makes `fw_log_get_timestamp()` return the cycle counter.

### 4) Configure UART + TX DMA (CubeMX)

Recommended settings:

- **USART**: pick a UART (commonly `USART2` on Nucleo-F446RE), configure baud (e.g. 115200 or higher).
- **DMA**: enable **USARTx_TX** DMA.
- **DMA mode**: set TX DMA to **Circular** (CubeMX often defaults to Normal).

NanoTrace also tries to force `hdmatx->Init.Mode = DMA_CIRCULAR` at runtime in `fw_transport_uart_dma_init()`, but you should still configure it correctly in CubeMX.

### 5) Initialize NanoTrace

Call once during init, after UART init:

- `fw_logger_init(g_log_buffer, sizeof(g_log_buffer));`
- `fw_transport_uart_dma_init(&huart2, g_log_buffer, sizeof(g_log_buffer));`

See `firmware/example_usage.c` for a minimal reference.

---

## Logging events (O(1))

Use:

- `fw_log_event(uint8_t id, uint32_t payload);`

This is constant-time: it writes a single packed record into the ring buffer and advances the pointer.

### Function timing (introspection example)

Pattern:

- Log a begin event at entry
- Log an end event at exit with payload = duration (cycles)

Example (from `firmware/example_usage.c`):

- `EVT_MYFUNC_BEGIN = 1`
- `EVT_MYFUNC_END   = 2`
- end payload = `t_end - t_start`

---

## Host tool (Python)

### Install dependencies

```bash
python -m venv .venv
source .venv/bin/activate
pip install -r requirements.txt
```

### Human-readable stream

```bash
python host/trace_host.py /dev/ttyACM0 --baud 115200 --mode human --ts-hz 180000000
```

- `--ts-hz` should match your `SystemCoreClock` (often **180000000** on F446RE).

### Chrome Trace (spans)

Emit a duration span using begin/end ids:

```bash
python host/trace_host.py /dev/ttyACM0 --baud 115200 --mode chrome --output trace.json \
  --ts-hz 180000000 --begin-id 1 --end-id 2 --span-name MyFunction
```

Stop capture with Ctrl+C. Then open `trace.json` in Chrome trace viewer:

- `chrome://tracing` (or `chrome://traces`)

---

## Notes & trade-offs

- **Continuous DMA streaming**: The UART DMA continuously transmits bytes from the ring buffer. The host may observe repeated/overwritten regions—this is expected for a circular capture area.
- **Event loss**: When the ring buffer fills, NanoTrace overwrites the oldest records (ring buffer behavior).
- **Baud rate**: For high event rates, increase baud rate (e.g. 921600+) to reduce host-side gaps.
- **Clock changes**: If your core clock changes, update `--ts-hz` to keep timestamps correct in microseconds.

---

## License

MIT.

