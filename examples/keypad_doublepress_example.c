#include "pdm_api.h"

// Demo mapping:
// - Keypad 1, Button 1:
//   - Single press: toggle CH2 ON/OFF (script override).
//   - Double press: release CH2 override (back to normal triggers).

static uint8_t g_ch2_on = 0;
static uint8_t g_waiting_single = 0;
static uint32_t g_first_down_ms = 0;
static uint32_t g_single_deadline_ms = 0;

static uint32_t u32_now()
{
  // Prefer snapshot time when available; this is a fallback.
  return (uint32_t)pdm_millis();
}

static void do_toggle_ch2()
{
  const uint8_t next = (uint8_t)!g_ch2_on;
  const int32_t rc = pdm_set_channel(2, next ? 1 : 0);
  if (rc >= 0) {
    g_ch2_on = next;
  }
  pdm_log_i32(2002, g_ch2_on ? 1 : 0);
  pdm_log_i32(2102, rc);
}

static void do_release_ch2()
{
  const int32_t rc = pdm_set_channel(2, 2);
  g_ch2_on = 0;
  pdm_log_i32(2202, rc);
}

__attribute__((export_name("on_tick")))
void on_tick(int32_t dt_ms)
{
  (void)dt_ms;

  static PdmSnapshotV1 snap;
  if (pdm_read_snapshot(&snap, (int32_t)sizeof(snap)) < 0) {
    return;
  }
  if (snap.version != PDM_SNAPSHOT_V1) {
    return;
  }

  PdmEventV1 ev;
  while (pdm_pop_event(&ev, (int32_t)sizeof(ev)) > 0) {
    if (ev.version != PDM_EVENT_V1) continue;

    if (ev.type == PDM_EVT_KEY_DOWN && ev.keypad == 1 && ev.button == 1) {
      const uint32_t t = ev.t_ms;

      // If we were waiting for a second press and it arrives quickly => double.
      if (g_waiting_single && (uint32_t)(t - g_first_down_ms) <= 350u) {
        g_waiting_single = 0;
        do_release_ch2();
      } else {
        g_waiting_single = 1;
        g_first_down_ms = t;
        g_single_deadline_ms = t + 350u;
      }
    }
  }

  // If the second press never arrived within the window => single press action.
  if (g_waiting_single && (int32_t)(snap.now_ms - g_single_deadline_ms) >= 0) {
    g_waiting_single = 0;
    do_toggle_ch2();
  }

  // Keep button lit while CH2 override is enabled (green).
  (void)pdm_set_keypad_led(1, 1, g_ch2_on ? 2 : 0);

  // Optional: show pressed-state bitfield (keypad1) for debugging.
  (void)u32_now;
}
