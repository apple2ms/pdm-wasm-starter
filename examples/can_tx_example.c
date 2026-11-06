#include "pdm_api.h"

// Example: script-owned CAN transmit
// - Sends one frame on CAN1 (bus=1), id 0x500, every 100ms.
// - Byte0 reflects CH2 ON/OFF (state bit0).
// - Byte1 reflects CH2 current in amps (clamped to 255).

static uint8_t g_inited = 0;

__attribute__((export_name("on_tick")))
void on_tick(int32_t dt_ms)
{
  (void)dt_ms;

  static PdmSnapshotV1 snap;
  if (pdm_read_snapshot(&snap, (int32_t)sizeof(snap)) < 0) return;

  if (!g_inited) {
    // Configure single-id TX, 10Hz
    if (pdm_can_tx_config(1, 0x500, 100) < 0) return;
    g_inited = 1;
  }

  uint8_t data[8] = {0};
  const uint8_t ch2_on = (uint8_t)((snap.ch_state[2] & 0x01) != 0);
  data[0] = ch2_on ? 1 : 0;

  uint32_t amps = snap.current_a[2];
  if (amps > 255) amps = 255;
  data[1] = (uint8_t)amps;

  if (pdm_can_tx_write(data, 8) == 0)
    (void)pdm_can_tx_enable(1);
}

