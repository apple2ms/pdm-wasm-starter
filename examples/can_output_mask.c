#include "pdm_api.h"

// Owns ALL 12 outputs. See docs/home-assistant-can.md before uploading.
#define COMMAND_ID 0x600u
#define COMMAND_SLOT 0
#define COMMAND_TIMEOUT_MS 500u

__attribute__((export_name("on_tick")))
void on_tick(int32_t dt_ms)
{
    (void)dt_ms;
    static PdmSnapshotV1 s;
    int32_t n = pdm_read_snapshot(&s, sizeof(s));
    uint16_t mask = 0;
    int valid = n == sizeof(s) && s.version == PDM_SNAPSHOT_V1
        && s.size_bytes == sizeof(s);
    if (valid && s.mainon && s.can_id[COMMAND_SLOT] == COMMAND_ID
        && s.can_age_ms[COMMAND_SLOT] <= COMMAND_TIMEOUT_MS) {
        int32_t value = s.can_value_x1000[COMMAND_SLOT];
        // Snapshot values are scaled by 1000, even with decimalPlaces=0.
        if (value >= 0 && value <= 4095000 && value % 1000 == 0)
            mask = (uint16_t)(value / 1000);
    }
    for (int32_t ch = 1; ch <= 12; ++ch) {
        int32_t want = (mask >> (ch - 1)) & 1u;
        // Retain OFF overrides on timeout rather than releasing to triggers.
        // Retry ON after main power returns: while main is off, want is zero.
        if (!valid || s.override_req[ch] != want)
            (void)pdm_set_channel(ch, want);
    }
}
