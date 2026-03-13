 import argparse
 import json
 import struct
 import sys
 from datetime import datetime

 import serial  # pyserial

 RECORD_STRUCT = struct.Struct("<BBHII")
 RECORD_SIZE = RECORD_STRUCT.size  # 12 bytes


 def parse_record(chunk: bytes):
     if len(chunk) != RECORD_SIZE:
         raise ValueError(f"Expected {RECORD_SIZE} bytes, got {len(chunk)}")
     event_id, flags, reserved, timestamp, payload = RECORD_STRUCT.unpack(chunk)
     return {
         "id": event_id,
         "flags": flags,
         "timestamp": timestamp,
         "payload": payload,
     }


def cycles_to_us(cycles: int, ts_hz: int) -> float:
    return (cycles * 1_000_000.0) / float(ts_hz)


def stream_human_readable(port: str, baud: int, ts_hz: int | None):
     with serial.Serial(port, baudrate=baud, timeout=1) as ser:
         print(f"[{datetime.now().isoformat()}] Listening on {port} @ {baud} baud...")
         buf = b""
         while True:
             data = ser.read(256)
             if not data:
                 continue
             buf += data
             while len(buf) >= RECORD_SIZE:
                 chunk, buf = buf[:RECORD_SIZE], buf[RECORD_SIZE:]
                 rec = parse_record(chunk)
                extra = ""
                if ts_hz is not None:
                    extra = f" t_us={cycles_to_us(rec['timestamp'], ts_hz):12.3f}"
                 print(
                     f"id={rec['id']:3d} ts={rec['timestamp']:10d} "
                    f"payload={rec['payload']:10d} flags={rec['flags']:02x}{extra}"
                 )


def stream_chrome_trace(
    port: str,
    baud: int,
    output_path: str,
    ts_hz: int,
    begin_id: int,
    end_id: int,
    span_name: str,
):
     events = []
     with serial.Serial(port, baudrate=baud, timeout=1) as ser:
         print(f"[{datetime.now().isoformat()}] Capturing trace from {port} @ {baud} baud...")
         buf = b""
         base_ts = None
         try:
             while True:
                 data = ser.read(256)
                 if not data:
                     continue
                 buf += data
                 while len(buf) >= RECORD_SIZE:
                     chunk, buf = buf[:RECORD_SIZE], buf[RECORD_SIZE:]
                     rec = parse_record(chunk)

                     ts = rec["timestamp"]
                     if base_ts is None:
                         base_ts = ts
                    ts_us = cycles_to_us(ts - base_ts, ts_hz)

                    ph = "i"
                    name = f"event_{rec['id']}"
                    if rec["id"] == begin_id:
                        ph = "B"
                        name = span_name
                    elif rec["id"] == end_id:
                        ph = "E"
                        name = span_name

                    event = {
                        "name": name,
                        "ph": ph,
                        "ts": ts_us,
                        "pid": 1,
                        "tid": 0,
                        "args": {"payload": rec["payload"], "flags": rec["flags"]},
                    }
                     events.append(event)
         except KeyboardInterrupt:
             pass

     trace = {"traceEvents": events}
     with open(output_path, "w", encoding="utf-8") as f:
         json.dump(trace, f)
     print(f"Wrote Chrome trace JSON to {output_path}")


 def main(argv=None):
     parser = argparse.ArgumentParser(description="Firmware trace host tool")
     parser.add_argument("port", help="Serial port (e.g. /dev/ttyUSB0 or COM3)")
     parser.add_argument("--baud", type=int, default=115200, help="Baud rate")
    parser.add_argument(
        "--ts-hz",
        type=int,
        default=180_000_000,
        help="Timestamp frequency in Hz (for STM32F446RE DWT cycles: use SystemCoreClock, often 180000000)",
    )
     parser.add_argument(
         "--mode",
         choices=["human", "chrome"],
         default="human",
         help="Output mode",
     )
     parser.add_argument(
         "--output",
         default="trace.json",
         help="Output file for Chrome trace mode",
     )
    parser.add_argument("--begin-id", type=int, default=1, help="Event id treated as Chrome span begin (ph=B)")
    parser.add_argument("--end-id", type=int, default=2, help="Event id treated as Chrome span end (ph=E)")
    parser.add_argument("--span-name", default="scope", help="Chrome span name for begin/end ids")
     args = parser.parse_args(argv)

     if args.mode == "human":
        stream_human_readable(args.port, args.baud, args.ts_hz)
     else:
        stream_chrome_trace(
            args.port,
            args.baud,
            args.output,
            args.ts_hz,
            args.begin_id,
            args.end_id,
            args.span_name,
        )


 if __name__ == "__main__":
     main()

