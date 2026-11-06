#pragma once

#include <stdint.h>
#include <stddef.h>

// Host API versioning
#define PDM_SNAPSHOT_V1 1
#define PDM_EVENT_V1 1

// Event types
typedef enum {
  PDM_EVT_NONE = 0,
  PDM_EVT_KEY_DOWN = 1,
  PDM_EVT_KEY_UP = 2,
} PdmEventType;

// Matches firmware struct layout (packed, little-endian).
typedef struct __attribute__((packed)) {
  uint16_t version;    // = PDM_EVENT_V1
  uint8_t type;        // PdmEventType
  uint8_t keypad;      // 1..4
  uint8_t button;      // 1..8
  uint8_t reserved[3];
  uint32_t t_ms;       // event time (millis)
  uint32_t duration_ms;// for KEY_UP; else 0
  uint32_t seq;        // monotonically increasing (best-effort)
} PdmEventV1;

// Matches firmware struct layout (packed, little-endian).
typedef struct __attribute__((packed)) {
  uint16_t version;     // = PDM_SNAPSHOT_V1
  uint16_t size_bytes;  // = sizeof(PdmSnapshotV1)

  uint32_t now_ms;
  uint8_t mainon;       // 0/1
  uint8_t state0;       // data1.o[0].state (see STATE0_* masks below)
  uint8_t reserved0[2];

  uint8_t keypresses[5]; // [0] unused, [1..4] keypads

  int8_t override_req[13];   // -1/0/1
  uint8_t ch_state[13];
  uint16_t current_a[13];
  uint32_t started_ms[13];

  uint8_t defaulton[13];
  uint8_t dc[13];
  uint8_t logic[13];
  uint8_t trig1_type[13];
  int16_t trig1_data[13];
  int16_t trig1_on_thr[13];
  int16_t trig1_off_thr[13];
  uint8_t trig1_dir[13];
  uint8_t trig2_type[13];
  int16_t trig2_data[13];
  int16_t trig2_on_thr[13];
  int16_t trig2_off_thr[13];
  uint8_t trig2_dir[13];
  uint8_t maxc[13];
  int32_t timeout_s[13];

  int16_t inp[10];
  int16_t temps[8];
  int16_t outps[13];
  int16_t sysmeas[4];

  uint32_t can_id[5];
  int32_t can_value_x1000[5];
  uint32_t can_age_ms[5];
} PdmSnapshotV1;

// Channel 0 state bit masks (must match firmware `types.h`)
#define PDM_STATE0_IGNITION_ON_MASK        (1u << 0) // ignition logical state
#define PDM_STATE0_VBAT_PROT_ACTIVE_MASK   (1u << 3) // under-voltage / GND fault latched
#define PDM_STATE0_VBAT_OVERRIDE_MASK      (1u << 4) // ignore protection
#define PDM_STATE0_WASM_ENABLED_MASK       (1u << 5) // user-script VM enabled
#define PDM_STATE0_WASM_ACTIVE_MASK        (1u << 6) // script ticking recently
#define PDM_STATE0_UNLOCK_MASK             (1u << 7) // config unlock + WiFi request

static inline uint8_t pdm_state0_has(uint8_t state0, uint8_t mask) { return (uint8_t)((state0 & mask) != 0); }
static inline uint8_t pdm_is_ignition_on(const PdmSnapshotV1* s) { return pdm_state0_has(s->state0, PDM_STATE0_IGNITION_ON_MASK); }
static inline uint8_t pdm_is_protection_active(const PdmSnapshotV1* s) { return pdm_state0_has(s->state0, PDM_STATE0_VBAT_PROT_ACTIVE_MASK); }
static inline uint8_t pdm_is_vbat_override(const PdmSnapshotV1* s) { return pdm_state0_has(s->state0, PDM_STATE0_VBAT_OVERRIDE_MASK); }
static inline uint8_t pdm_is_unlocked(const PdmSnapshotV1* s) { return pdm_state0_has(s->state0, PDM_STATE0_UNLOCK_MASK); }
static inline uint8_t pdm_wasm_enabled(const PdmSnapshotV1* s) { return pdm_state0_has(s->state0, PDM_STATE0_WASM_ENABLED_MASK); }
static inline uint8_t pdm_wasm_active(const PdmSnapshotV1* s) { return pdm_state0_has(s->state0, PDM_STATE0_WASM_ACTIVE_MASK); }

// Imports (whitelisted host API).
__attribute__((import_module("env"), import_name("pdm_read_snapshot")))
int32_t pdm_read_snapshot(void* dst, int32_t maxBytes);

__attribute__((import_module("env"), import_name("pdm_pop_event")))
int32_t pdm_pop_event(void* dst, int32_t maxBytes);

__attribute__((import_module("env"), import_name("pdm_set_channel")))
int32_t pdm_set_channel(int32_t ch, int32_t on);

// Config changes (RAM only; not persisted to EEPROM unless done separately).
// Returns 0 on success.
// key (u8):
//   1 = dc (duty %) : 0/1 full, 2..100 pwm duty
//   2 = ledcolour   : 0..9
//   3 = defaulton   : 0/1
//   4 = softstart   : 0..255
//   5 = maxc        : 0..255 (0 disables)
__attribute__((import_module("env"), import_name("pdm_cfg_set_u8")))
int32_t pdm_cfg_set_u8(int32_t ch, int32_t key, int32_t value);

#define PDM_CFG_U8_DC_PERCENT   1
#define PDM_CFG_U8_LEDCOLOUR    2
#define PDM_CFG_U8_DEFAULTON    3
#define PDM_CFG_U8_SOFTSTART    4
#define PDM_CFG_U8_MAXC         5

static inline int32_t pdm_cfg_set_dc_percent(int32_t ch, int32_t dc_percent) { return pdm_cfg_set_u8(ch, PDM_CFG_U8_DC_PERCENT, dc_percent); }
static inline int32_t pdm_cfg_set_ledcolour(int32_t ch, int32_t ledcolour) { return pdm_cfg_set_u8(ch, PDM_CFG_U8_LEDCOLOUR, ledcolour); }
static inline int32_t pdm_cfg_set_defaulton(int32_t ch, int32_t def) { return pdm_cfg_set_u8(ch, PDM_CFG_U8_DEFAULTON, def); }
static inline int32_t pdm_cfg_set_softstart(int32_t ch, int32_t ss) { return pdm_cfg_set_u8(ch, PDM_CFG_U8_SOFTSTART, ss); }
static inline int32_t pdm_cfg_set_maxc(int32_t ch, int32_t maxc) { return pdm_cfg_set_u8(ch, PDM_CFG_U8_MAXC, maxc); }

// i32 config setters
__attribute__((import_module("env"), import_name("pdm_cfg_set_i32")))
int32_t pdm_cfg_set_i32(int32_t ch, int32_t key, int32_t value);

#define PDM_CFG_I32_TIMEOUT_S   1
static inline int32_t pdm_cfg_set_timeout_s(int32_t ch, int32_t timeout_s) { return pdm_cfg_set_i32(ch, PDM_CFG_I32_TIMEOUT_S, timeout_s); }

// Script-owned CAN TX (single frame, rate-limited).
// Configure once, then write data whenever it changes. Firmware transmits at period_ms.
__attribute__((import_module("env"), import_name("pdm_can_tx_config")))
int32_t pdm_can_tx_config(int32_t bus, int32_t id, int32_t period_ms);

__attribute__((import_module("env"), import_name("pdm_can_tx_enable")))
int32_t pdm_can_tx_enable(int32_t enable);

__attribute__((import_module("env"), import_name("pdm_can_tx_write")))
int32_t pdm_can_tx_write(const void* data, int32_t len);

__attribute__((import_module("env"), import_name("pdm_millis")))
int32_t pdm_millis(void);

__attribute__((import_module("env"), import_name("pdm_log_i32")))
void pdm_log_i32(int32_t tag, int32_t value);

// Keypad LED helper (PDM firmware encodes colors as simple RGB bitfields).
// keypad: 1..4, button: 1..6 (1-based)
// colorCode: 0..7 (0=off), or -1 to release control back to firmware LED logic.
// Returns 0 on success, negative on error.
__attribute__((import_module("env"), import_name("pdm_set_keypad_led")))
int32_t pdm_set_keypad_led(int32_t keypad, int32_t button, int32_t colorCode);

// Scalar telemetry helpers also exported by the firmware.
__attribute__((import_module("env"), import_name("pdm_get_current_a")))
int32_t pdm_get_current_a(int32_t ch);
__attribute__((import_module("env"), import_name("pdm_get_state")))
int32_t pdm_get_state(int32_t ch);

_Static_assert(sizeof(PdmEventV1) == 20, "Event ABI mismatch");
_Static_assert(sizeof(PdmSnapshotV1) == 563, "Snapshot ABI mismatch");

_Static_assert(offsetof(PdmSnapshotV1, override_req) == 17, "Override offset mismatch");
_Static_assert(offsetof(PdmSnapshotV1, can_id) == 503, "CAN ID offset mismatch");
_Static_assert(offsetof(PdmSnapshotV1, can_value_x1000) == 523, "CAN value offset mismatch");
_Static_assert(offsetof(PdmSnapshotV1, can_age_ms) == 543, "CAN age offset mismatch");
