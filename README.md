# LDperformance PDM / PMU WebAssembly scripting starter

Build and upload custom C automation scripts for the
[LDperformance PDM / PMU](https://ldperformanceusa.com/product/pdm-pmu/),
a 12-channel power distribution module. Scripts can use keypad inputs, current
measurements, and CAN signals to automate output behavior.

The starter kit includes the public API header, example scripts, build tools,
and CAN integration guides.

## Quick start

Install Python 3, LLVM Clang with the WebAssembly backend, and LLD (`wasm-ld`).
On macOS (Apple's system clang is insufficient):

```sh
brew install llvm lld wabt
```

On Debian/Ubuntu, or Windows using WSL with Ubuntu:

```sh
sudo apt update
sudo apt install python3 clang lld wabt
```

Clone and build:

```sh
git clone https://github.com/apple2ms/pdm-wasm-starter.git
cd pdm-wasm-starter
python3 tools/build.py --all
python3 tools/build.py examples/keypad_doublepress_example.c -o build/script.wasm
```

If needed, set `CLANG` and `WASM_LD` to full executable paths.
The tool checks the 16 KB size limit and runs `wasm-validate` when installed.
Compiler/linker references: [Clang](https://clang.llvm.org/docs/UsersManual.html),
[LLD WebAssembly](https://lld.llvm.org/WebAssembly.html).

## Examples

| Example | Behavior |
| --- | --- |
| `keypad_doublepress_example.c` | Keypad 1/button 1 toggles CH2 on single press; double press releases override; controls button LED |
| `can_tx_example.c` | Transmits CH2 state/current on CAN1, standard ID 0x500, every 100 ms |
| `can_output_mask.c` | Controls all 12 channels from a U16 CAN parameter; commands expire after 500 ms |
| `blink_channel2.wat` | Minimal WebAssembly text example: toggles CH2 every accumulated second |

For the WAT example: `wat2wasm examples/blink_channel2.wat -o build/blink_channel2.wasm`.
Read [CAN setup](docs/home-assistant-can.md) before using the output-mask example:
it owns every output and requests OFF when commands stop. Build examples separately;
the PDM runs only one module at a time.

## Upload and enable

1. Unlock the PDM and connect to its WiFi.
2. Open `http://192.168.4.1` and find Scripting / User Script (WASM).
3. Upload the chosen `.wasm`, then select **Send Script to Main MCU**.
4. Check Enabled/Active in the app or query `wasm_status` over the PDM's main USB serial port.

A successful transfer replaces `/script.wasm` in the main MCU's LittleFS and requests reload.
The main MCU also loads that file on boot when scripting is enabled.
Use the app's Save/Persist to retain enable/disable preferences across reboots.
Disable scripting from the app to recover from unexpected script behavior.

## Runtime contract

Export `void on_tick(int32_t dt_ms)`. No `main`, Arduino API, WASI, libc, filesystem,
networking, or blocking delays. Imports come from `env` in [pdm_api.h](include/pdm_api.h).

- One module, maximum 16,384 bytes; linear memory maximum 2 pages / 128 KiB.
- Ticks approximately every 50 ms; elapsed `dt_ms` is clamped to 200 ms.
- About 3 ms execution budget per tick, checked by the interpreter; a trap unloads the script.
- Use persistent C globals for state; bounded loops and timers for work across ticks.
- Output overrides pass through firmware channel control. Main power and configured
  protections still apply. An accepted request does not confirm that the output energized.
- Unload/disable/trap clears overrides and script CAN transmission; normal channel triggers
  resume. This can turn an output on if its normal configuration requests it.
- RAM configuration changes are not automatically reverted on script unload. A separate
  save of device configuration can persist them; avoid changing protection settings casually.

## CAN databases

[Download DBC and CANx files and see the import guide](can/README.md) for
PDM telemetry, ECU commands, and CAN keypads.

## Documentation and checks

- [Host API and snapshot](docs/api.md)
- [Native CAN control with updated firmware (no script needed)](docs/native-can-control.md)
- [Home Assistant / ESP32 CAN script for older firmware](docs/home-assistant-can.md)
- [USB serial command reference and examples](docs/serial.md)

```sh
python3 tools/build.py --all
node tests/can_output_mask.mjs
```

The host test executes the compiled output-mask module with mocked firmware imports.
Compilation and host simulation do not verify device timing, wiring, protection behavior,
or physical outputs. Commission on a PDM with suitable test loads before installation.

Compatibility: documents the PDM5 implementation inspected on 2026-11-06, snapshot/event
ABI V1. Firmware versions without these imports need an update. There is no ABI discovery
command; check snapshot version/size and `wasm_status` after upload.
