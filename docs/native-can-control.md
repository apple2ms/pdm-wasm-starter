# Native CAN output control

This interface requires firmware containing `can_output_control.h`. Older firmware does
not implement generic ECU type 39. Flash the updated main RP2040 firmware before using it;
no WASM script or CAN parameter slot is needed. The EEPROM layout is unchanged.

See the [CAN databases and import guide](../can/README.md) for the
ECU-profile DBC and the matching telemetry decoders.

## Generic controller (ESP32 / Home Assistant)

Select **ECU type 39** using the checksummed serial command body `s,1,6,39`.
Set **duty `dc=1`** on each channel to be CAN controlled (for example `o,12,dc=1`).
Other channels retain their normal trigger behavior. Save once using `s,1,2,3`.
ECU type 39 is currently selected through serial; older app ECU lists may not show it.
Changing ECU type through the UI will leave generic mode.

Send standard-ID classic CAN **data frames** on the ECU bus (**CAN0**):

| Field | Value |
| --- | --- |
| CAN ID | `0x600` (11-bit standard) |
| DLC | Exactly 2 |
| Byte 0 | CH1–CH8, bit 0 = CH1 |
| Byte 1 | CH9–CH12, bits 0–3; bits 4–7 must be zero |
| Bit value | 1 = request ON; 0 = request OFF |
| Suggested refresh | Every 100 ms |
| Command timeout | OFF after more than 2000 ms without a valid command, checked on the main loop |

Examples: `01 00` = CH1 only; `00 08` = CH12 only; `01 08` = CH1+CH12;
`FF 0F` = all 12; `00 00` = all OFF. Every frame replaces the entire requested mask.
An unselected channel (`dc != 1`) is not controlled by the mask.

```c
uint16_t mask = desired_outputs & 0x0FFF;
uint8_t payload[2] = {(uint8_t)mask, (uint8_t)(mask >> 8)};
// Send standard ID 0x600, DLC 2, on CAN0 using your ESP32 CAN driver.
```

Use the PDM's configured CAN0 speed (normally 500 kbit/s), a suitable CAN transceiver,
correct termination, and common reference. Avoid ID collisions. Start with an all-zero mask.
If the ESP32 loses Home Assistant but continues sending the previous mask, the PDM still
sees a live controller. Implement the desired upstream timeout on the ESP32 as well.

**Generic mode is exclusive for selected outputs:** CAN OFF/timeout wins over normal
triggers, default-on and manual/test ON. An active WASM override has higher priority;
disable/release it if native CAN should be in charge. Main/ignition power must be available.
Current/temperature protections remain in the normal firmware channel-control path.
Repeated ON frames do not restart soft start or clear a latched current fault. Send OFF
then ON to request a restart after a fault, subject to normal protection checks.
A continuously asserted ON request can restart a channel after its configured channel
runtime timeout turns it off; use the sender to time a load when it must remain OFF afterward.

Rejected frames (wrong ID/type, RTR, wrong DLC, or nonzero reserved bits) do not change
outputs or refresh the watchdog. Unrelated bus traffic does not extend command life.
Bus restart, main power-off and ECU profile initialization invalidate the previous command.
After recovery, send a fresh mask; the PDM does not restore an old command from EEPROM.
The receive ISR keeps a dedicated latest-command mailbox; rapid commands may be coalesced
into the latest complete mask, without unrelated telemetry overwriting that mask.

## Megasquirt compatibility

Keep **ECU type 10**, select CAN-controlled channels with **dc=1**, and keep using the
existing extended **29-bit wire ID `0x012C02B8`**. Inside can2040 this is `0x812C02B8`
(decimal 2167145144), including its extended-ID flag. The old `0x81180BB8` source comment
was incorrect. Do not include can2040's bit-31 flag in an ESP32 driver's wire identifier.
This change preserves the actual received ID; it does not change the Megasquirt sender's
configuration or the PDM's outgoing MS request/set frames.

Payload bits match generic mode: byte 0 covers CH1–8; byte 1 bits 0–3 cover CH9–12.
For legacy senders, DLC 1 is accepted and requests CH9–12 OFF. DLC 2–8 is accepted;
extra bytes and the upper nibble of byte 1 are ignored. RTR frames and invalid DLCs are
rejected. Data is not inverted on this incoming control message.

Unlike generic mode, **Megasquirt retains shared control with normal triggers**:
ON may come from CAN or a trigger, and CAN OFF/timeout releases only the CAN contribution.
A trigger can therefore keep an output ON. Configure no triggers and default OFF if CAN
should be its only normal source. WASM overrides retain priority. Only valid output-command
frames refresh the two-second watchdog; all 12 channels participate in timeout cleanup.

## Configuration commands

All bodies above need an additive checksum and LF. With the starter kit:

```sh
python3 tools/serial_command.py --port /dev/cu.usbmodemXXXX 's,1,6,39'
python3 tools/serial_command.py --port /dev/cu.usbmodemXXXX 'o,12,dc=1'
python3 tools/serial_command.py --port /dev/cu.usbmodemXXXX 's,1,2,3'
```

Use `cfg_snapshot` to confirm channel settings (`o,...` setters do not emit `d`).
Read actual states/faults through the existing telemetry: BASE+9 contains CH0–7 states,
BASE+10 contains CH8–12 states; bit 0 is the ON indicator. This command protocol has no
separate acknowledgement frame, and an ON request is not proof that a load energized.
Commission with test loads: host regression tests and a successful firmware build do not
verify actual CAN wiring, timing, power outputs, or protections on hardware.
