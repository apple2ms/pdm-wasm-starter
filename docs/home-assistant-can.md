# Home Assistant / ESP32 control of all 12 outputs

> Updated firmware also supports [native CAN control](native-can-control.md) without a
> script or parameter slot. The script below remains useful for older firmware.

The supplied `can_output_mask.c` uses the existing script API and one CAN parameter slot.
It does not require 12 parameter slots or the Megasquirt ECU mode. It is an example
application protocol, not a native command understood by an unconfigured PDM.

## Wiring and bus

Use the ECU bus (CAN0), matching its configured speed (normally 500 kbit/s).
The ESP32 requires a compatible CAN transceiver, correct bus termination, and a common
reference connection. CAN1 is normally the keypad bus; the normal five CAN parameter
slots are processed from CAN0. Do not assume CAN1 receives generic parameters.
Select an unused standard CAN ID; this example uses 0x600. If changed, change both
`COMMAND_ID` in the script and the configured slot ID. Avoid collisions with other devices.

## PDM setup

Back up configuration. This script owns all 12 outputs. Review every load before enabling.
Configure the main/ignition condition so main power is available for the trailer; scripting
cannot turn the special channel 0 on. Keep normal channel current limits and fault settings.
For predictable operation use no normal triggers, `defaulton=0`, and full duty (`dc=0`)
on controlled channels. Do not select Megasquirt mode for this approach.

Configure CAN parameter slot 0 (first slot) with these settings. Commands below omit the
checksum for readability: send each using `tools/serial_command.py` or the configuration UI.

```text
c,0,name=HA_MASK
c,0,canid=0x600
c,0,byteOffset=0
c,0,type=6
c,0,multiplier=1
c,0,divider=1
c,0,offset=0
c,0,decimalPlaces=0
c,0,timeoutvalue=0
```

Type 6 is U16 little-endian. Set all scaling fields explicitly. Clear any old live slot value
by sending a zero command before activating the script. Save configuration once with
`s,1,2,3` (checksum required); do not repeatedly write EEPROM for output control.
Build `examples/can_output_mask.c`, upload it, send it to the main MCU, and check active status.
Only one script can run: combine this logic with other automation in a single module if needed.

## ESP32 / Home Assistant side

Send standard (11-bit) classic CAN data frames, ID **0x600**, DLC **2**, every **100 ms**.
The payload is an unsigned little-endian 12-bit desired state mask:

```c
uint16_t mask = desired_outputs & 0x0FFF;
uint8_t payload[2] = { (uint8_t)mask, (uint8_t)(mask >> 8) };
// Send using your ESP32 CAN driver's normal standard-ID data-frame API.
```

| Desired outputs | Mask | Payload bytes (hex) |
| --- | --- | --- |
| All OFF | 0x0000 | 00 00 |
| CH1 ON only | 0x0001 | 01 00 |
| CH8 ON only | 0x0080 | 80 00 |
| CH9 ON only | 0x0100 | 00 01 |
| CH12 ON only | 0x0800 | 00 08 |
| CH1 and CH12 ON | 0x0801 | 01 08 |
| All ON | 0x0FFF | FF 0F |

Maintain a complete desired-state mask in the ESP32; change individual bits when Home
Assistant changes a switch and resend the whole mask. Start with zero after boot. Decide
how your ESP32 handles losing Home Assistant: if it keeps resending an old mask, the PDM
cannot detect that upstream disconnection. Expire the ESP32's desired state or stop sending
according to the installation's requirements.

The script requests OFF when the slot age exceeds **500 ms**, its configured ID differs,
its decoded value is outside 0–4095 or nonintegral, or main power is unavailable. Recovery
uses the latest fresh mask. This deadline is checked on script ticks (~50 ms); it is not a
hard real-time guarantee. The firmware parameter timeout is separately about 1 second.
Use exactly DLC 2: the parameter decoder is not a raw frame validator.

The script holds OFF overrides on timeout. If scripting is disabled, unloaded or trapped,
overrides are released to normal triggers/defaults. Therefore this software timeout alone
is not a guaranteed shutdown mechanism in every fault mode. Read back actual output
telemetry and fault status; a CAN command or accepted request is not an acknowledgement
that a physical load energized.

## Older firmware: native Megasquirt receive path

The older firmware originally inspected recognizes extended wire ID **0x012C02B8** on CAN0 with `ecutype=10`
and channel `dc=1`. The source compares the decimal literal `2167145144`, which is `0x812C02B8`
including can2040's bit-31 extended-ID flag (its nearby `0x81180BB8` comment is stale);
do not put that flag into an ESP32 driver's 29-bit identifier. This incoming control frame
is different from the PDM's outgoing Megasquirt set/request frames documented in the manual.

Before the native CAN control update, this path had these limitations:

- Its first loop reads bits `ch-1` from byte 0 even for channels 9–12.
- The byte 1 handling covers only channels 9–10 and can conflict with that first loop.
- Its timeout cleanup covers only channels 1–10, and freshness is reset by any CAN0 frame,
  not just the output command.
- It shares control with trigger logic; a trigger can keep an output ON.

Use the script above on older firmware, or update the main MCU and use
[native CAN control](native-can-control.md). The update fixes all 12 bits, command-specific
freshness, frame validation, and adds a standalone generic mode with exclusive control.
