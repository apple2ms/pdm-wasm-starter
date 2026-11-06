# PDM host API (V1)

Include `pdm_api.h`. Every import is in module `env`. All function arguments and returns
use wasm i32 (pointers are offsets into module memory). Use the declarations in the header.

| Function | Behavior |
| --- | --- |
| `pdm_get_current_a(ch)` | Whole amps, channels 1–12; -1 for invalid channel |
| `pdm_get_state(ch)` | Raw firmware state byte, channel 0–12; -1 if invalid |
| `pdm_read_snapshot(dst, maxBytes)` | Copies up to maxBytes; returns bytes copied or negative error |
| `pdm_pop_event(dst, maxBytes)` | Pops keypad event; 1=event, 0=none, negative=error |
| `pdm_set_channel(ch, on)` | Channels 1–12: 0=force OFF, 1=force ON, 2=release to triggers; 0=accepted, -1=invalid channel, -2=main power off for ON |
| `pdm_millis()` | Uptime in ms; treat as uint32_t for wraparound arithmetic |
| `pdm_log_i32(tag, value)` | Logs `[WASM] tag=value` on main RP2040 USB serial; avoid high-rate logging |
| `pdm_set_keypad_led(keypad, button, color)` | Keypad 1–4, button 1–6; -1 releases normal LED control |
| `pdm_cfg_set_u8(ch, key, value)` | RAM channel configuration, see keys below |
| `pdm_cfg_set_i32(ch, key, value)` | RAM channel configuration, key 1=timeout in seconds, 0–86400 |
| `pdm_can_tx_config(bus, id, period_ms)` | Configures one periodic standard CAN frame; bus 0/1, ID 0–0x7FF, period 20–1000 ms |
| `pdm_can_tx_write(data, len)` | Copies payload, sets DLC (0–8); configure first |
| `pdm_can_tx_enable(enable)` | Enables/disables configured periodic frame; disable before changing its ID |

Most setters return 0 on success and a negative error otherwise. Always check results in
production scripts. In particular `pdm_set_channel` success means a request was accepted;
it does not report physical switch-on success or override protection faults.

LED colors: 0=off, 1=red, 2=green, 3=blue, 4=yellow, 5=cyan, 6=magenta, 7=white;
8 and 9 also map to yellow. Use -1 to release.

RAM u8 configuration keys (channels 1–12):

| Key / helper | Values |
| --- | --- |
| 1 / `pdm_cfg_set_dc_percent` | 0 or 1=full ON; 2–100=PWM percent; this is not an OFF switch |
| 2 / `pdm_cfg_set_ledcolour` | 0–9 |
| 3 / `pdm_cfg_set_defaulton` | 0/1 |
| 4 / `pdm_cfg_set_softstart` | 0–255 |
| 5 / `pdm_cfg_set_maxc` | 0–255; 0 disables this current limit |

These setters do not write EEPROM. Changes remain in device RAM after script unload, and
can be included in a later configuration save. Keep protection settings configured for the load.

## Snapshot and events

`PdmSnapshotV1` is packed, little-endian, 563 bytes. The header gives the exact field order
and types. Verify bytes returned, `version == PDM_SNAPSHOT_V1`, and `size_bytes == sizeof(s)`.
Read channel arrays with indices 1–12; channel 0 is a special system channel.

The snapshot provides uptime, main power availability, channel 0 state, keypad press masks,
requested overrides (-1/0/1), raw channel state bytes, whole-amp channel currents, start times,
channel trigger/configuration fields, input/temperature/output/system measurement arrays,
and five decoded CAN IDs, values, and reception ages. Measurement arrays mirror firmware
integer storage; do not assume they are floating-point volts or degrees without checking the
firmware's telemetry scaling for the installed version.

`can_value_x1000[i]` is the configured decoded value multiplied by 1000, rounded to int32.
`can_age_ms[i]` is unsigned elapsed time since that slot's last reception timestamp.
Set an explicit timeout policy; a newly initialized timestamp is not proof of a received frame.
The example's initial value and configured timeout value are both zero so this cannot request ON.

`state0` masks/helpers are in the header: ignition, voltage protection, protection override,
unlock, WASM enabled/active. `mainon` must be true for ON requests. Physical channel states
are bitfields, not booleans: bit 0 indicates ON; use `(s.ch_state[ch] & 1) != 0`.

`PdmEventV1` is 20 bytes: version, type (1=down, 2=up), keypad 1–4, button 1–8,
timestamp, release duration, sequence. Events use a small best-effort queue (16 entries
with ring-buffer bookkeeping); drain it with bounded work and expect possible dropped events.
LED control supports buttons 1–6 even though events have room for 8.

## CAN limitations

There is no raw CAN receive import, filter registration, or arbitrary-frame receive queue.
Read decoded values from the five configured CAN parameter slots. Keypad events are also
available through their separate API. One U16 value can encode 12 independent output bits.

Transmit is one configured standard-ID frame on either physical bus, with up to 8 bytes at
1–50 Hz. It is periodic, not a raw send-once API; configure, write the initial payload, then
enable. It stops on module unload. Extended-ID TX and CAN FD are not exposed.
