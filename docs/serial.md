# Main RP2040 USB serial commands

Connect to the **main RP2040 USB CDC serial port**, not the Pico2W USB port or keypad bridge.
A terminal can use 115200 baud; the USB CDC connection does not use that baud to clock a UART.
The board-to-board UART is a separate internal transport.

Configuration commands are ASCII, terminated by LF (CRLF also accepted):

```text
command,parameters,chk=DECIMAL_SUM

```

Checksum = sum of the ASCII bytes before `,chk=`, modulo 256. Do not include `,chk=`,
its digits, or the line ending in the sum. It is an additive checksum, not two's complement.
No 0xAA/0x55 binary envelope is used for these configuration commands.
Keep each line at most 127 characters excluding LF (firmware buffer is 128 bytes).

Print a correctly encoded command:

```sh
python3 tools/serial_command.py 'set_keypad_bridge,1'
```

Send it (optional pyserial dependency):

```sh
python3 -m pip install pyserial
python3 tools/serial_command.py --port /dev/cu.usbmodemXXXX 'set_keypad_bridge,1'
# Linux: /dev/ttyACM0; Windows: COM3, as appropriate
```

The helper only sends when `--port` is supplied and prints received lines for three seconds.
Debug and telemetry lines may interleave with responses. Setters normally reply `d` on their
own line, or `Err` for an error. Missing/bad checksum can be discarded with no response;
a `d` does not guarantee every supplied field was recognized. Query/read back configuration.

## Integration command reference

Bodies below omit the automatically appended checksum and LF.

| Command body | Meaning |
| --- | --- |
| `set_keypad_bridge,1` / `set_keypad_bridge,0` | Enable/disable forwarding keypad frames unchanged from CAN1 to CAN0 for another PDM |
| `set_keypad_bus,1` / `set_keypad_bus,0` | Choose keypad CAN1 (normal) / CAN0 (secondary PDM) |
| `get_dual_pdm` | Query keypad bus and bridge settings |
| `wasm_status` | Response `wasm_status,<enabled>,<active>,<loaded_bytes>,<last_error>,chk=...` |
| `wasm_enable,1` / `wasm_enable,0` | Enable/load `/script.wasm`, or disable/unload |
| `c,0,canid=0x600` | Set first monitored CAN parameter's ID |
| `c,0,type=6` | Set U16 little-endian decoding |
| `o,1,df=0` | Set CH1 default OFF |
| `o,1,dc=0` | Set CH1 full duty (does not itself switch it on) |
| `s,1,2,3` | Save current configuration to EEPROM |
| `cfg_snapshot` | Read chunked ASCII configuration snapshot |

`set_keypad_bridge` forwards keypad events; it is not a generic CAN tunnel or an output
control command. The two keypad settings change RAM and need a save to survive reboot.
Saving configuration briefly stops/restarts CAN buses. Use a suitable commissioning state.
`wasm_enable` acknowledgement is not a successful-load check: query `wasm_status` afterward.

CAN slot configuration fields: `name`, `canid`, `byteOffset`, `type`, `multiplier`, `divider`,
`offset`, `decimalPlaces`, `timeoutvalue`. Slot indices are 0–4. Data types:
1=U8, 2=S8, 3=S16 big-endian, 4=U16 big-endian, 5=S16 little-endian,
6=U16 little-endian, 7=single bit (offset selects bit 0–7).

Channel commands use physical channel indices 1–12; channel 0 has system-specific meanings.
This is a focused public integration reference. Firmware update/script binary-transfer
protocols are separate; upload scripts through the supported web UI.

Channel configuration uses short keys in this firmware: `df` (defaulton), `ss` (softstart),
`lg` (logic), `mn` (min current), `mx` (max current), `to` (timeout), `dc` (duty),
`set` (settings), `lc` (LED color). Long field names in telemetry are not necessarily accepted
as setter keys. The `o,...` setter currently does not emit `d`; read back `cfg_snapshot`.
