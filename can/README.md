# PDM5 CAN databases

Import the DBC for the device and bus you are configuring. The message IDs in this guide are hexadecimal. Set the interface bitrate to match the bus. CAN0 defaults to 500 kbit/s, and CAN1 runs at 500 kbit/s.

Open a file below and select **Download raw file**, or download the repository ZIP to get the whole bundle.

| DBC | Use it for |
| --- | --- |
| [pdm5_primary.dbc](pdm5_primary.dbc) | Primary PDM5 telemetry on CAN0, IDs `0x668–0x672`. Use this for a single PDM5 at the factory base. |
| [pdm5_secondary.dbc](pdm5_secondary.dbc) | Second PDM5 telemetry on CAN0, IDs `0x678–0x682`, matching the configurator's Secondary preset. |
| [pdm5_ecu_profiles.dbc](pdm5_ecu_profiles.dbc) | Optional CAN0 frames for Generic output control, Megasquirt output control and keypad data, or EMU keypad data. Use the messages for the selected ECU profile. |
| [ldp_keypad_mode2.dbc](ldp_keypad_mode2.dbc) | LDP six-button keypad levels, RGB/sleep, and address/bitrate commands for slots 1–4 on CAN1. Use it on CAN0 to decode forwarded buttons and secondary PDM RGB traffic. |
| [ldp_keypad_mode2_lighting.dbc](ldp_keypad_mode2_lighting.dbc) | LDP mode 2 brightness and backlight commands for slots 1–4. See the DLC filter below. |
| [blink_pkp2600si.dbc](blink_pkp2600si.dbc) | Blink CANopen frames used with the PDM's 12-key layout, including NMT, key and LED PDOs, brightness, and lighting SDO traffic. |
| [ldp_keypad_mode0.dbc](ldp_keypad_mode0.dbc) | Standalone LDP keypad mode 0 at the boot preset addresses. Includes J1939-style keypad reports, LED and backlight messages, and the CANopen frames handled by this mode. |
| [ldp_keypad_mode1.dbc](ldp_keypad_mode1.dbc) | Standalone LDP keypad mode 1 at base `0x15`. Byte 0 carries a rotating test pattern in the current firmware. The latched buttons drive LEDs locally. |

## Connect a dash or logger

- For two PDM5 units using the role presets, import both telemetry DBCs on CAN0. A custom broadcast base shifts all 11 message IDs by the same amount. The full-state frame at base + 9 carries ignition in byte 0, bit 0. At the preset bases that is ID `0x671` for the primary and `0x681` for the secondary.
- Each telemetry frame has DLC 8 and repeats roughly every 120 ms. Currents are whole amperes, temperatures are degrees Celsius, and voltage and analog fields retain their raw wire counts. Use the full state flags to distinguish an ON request from a faulted output.
- Choose the primary or secondary PDM5 DBC by the unit’s configured telemetry base on the physical CAN bus.
- The current CANx files [pmu.canx](pmu.canx) and [pmu2.canx](pmu2.canx) describe offsets 0–5 and 6–10 of the same `0x668` broadcast. Import both for the full primary PDM telemetry. Use the current telemetry DBCs with firmware that broadcasts version `0x10`.

## Connect a keypad or controller

- The first LDP keypad sends buttons on `0x195` and receives RGB on `0x215`. For example, DLC 8 data `01 00 00 00 00 00 00 00` on `0x195` means button 1 is pressed. A primary PDM5 with keypad forwarding enabled puts that same frame on CAN0.
- Mode 2 lighting for slots 2–4 shares IDs `0x215`, `0x214`, and `0x213` with RGB for slots 1–3. Filter by DLC before decoding, using 4 bytes for lighting and 8 bytes for RGB, or load each DBC in a separate view. On a shared ID the keypad firmware may process the other slot's traffic in either direction. Slot 1 lighting uses `0x216`.
- Select the LDP or Blink decoder for the physical keypad at each slot. The key and LED IDs overlap, and the payloads depend on the keypad type. The PDM uses the 12-key LED layout after detecting Blink. A 6-key PKP-2300SI has a different LED layout.
- To send output requests, match the PDM's ECU profile and output Duty setting in the [native CAN control guide](../docs/native-can-control.md). For example, standard ID `0x600`, DLC 2, data `01 08` requests outputs 1 and 12 in Generic mode. The Megasquirt request uses extended wire ID `0x012C02B8`. The DBC uses DLC 2 to expose all 12 requests, while firmware accepts DLC 1–8 in that profile.
- ECU sensor frames read through configurable CAN receive slots use the transmitting ECU's database. USB-to-CAN bridge traffic carries the original CAN identifiers and payloads. Decode it using the DBC for the connected devices.

[PDM user manual, including CAN protocol, keypad and dual-PDM sections](https://ldperformance.net/user-manual-PDM.pdf)
