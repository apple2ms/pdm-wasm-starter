#!/usr/bin/env python3
"""Print a checksummed command, or send it to the main RP2040 USB serial port."""
import argparse
import time
p = argparse.ArgumentParser(description=__doc__)
p.add_argument("command", help="ASCII command without checksum")
p.add_argument("--port", help="main RP2040 USB serial port; omit to only print")
a = p.parse_args()
if any(c in a.command for c in "\r\n") or ",chk=" in a.command:
    p.error("provide one command without checksum or line ending")
body = a.command.encode("ascii")
wire = body + f",chk={sum(body) & 255}\n".encode()
if len(wire.rstrip(b"\n")) > 127:
    p.error("command exceeds firmware line buffer")
if not a.port:
    print(wire.decode(), end="")
else:
    import serial  # optional: python3 -m pip install pyserial
    with serial.Serial(a.port, 115200, timeout=0.2) as port:
        port.write(wire)
        port.flush()
        deadline = time.monotonic() + 3
        while time.monotonic() < deadline:
            line = port.readline()
            if line:
                print(line.decode(errors="replace"), end="")
