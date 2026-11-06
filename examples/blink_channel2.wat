(module
  (import "env" "pdm_set_channel" (func $set_channel (param i32 i32) (result i32)))
  (import "env" "pdm_log_i32"     (func $log_i32     (param i32 i32)))

  (memory 1 1)

  (global $acc_ms (mut i32) (i32.const 0))
  (global $state  (mut i32) (i32.const 0))

  ;; Toggle channel 2 every 1000ms.
  (func (export "on_tick") (param $dt_ms i32)
    (global.set $acc_ms (i32.add (global.get $acc_ms) (local.get $dt_ms)))

    (if (i32.ge_u (global.get $acc_ms) (i32.const 1000))
      (then
        (global.set $acc_ms (i32.sub (global.get $acc_ms) (i32.const 1000)))
        (global.set $state (i32.xor (global.get $state) (i32.const 1)))
        (call $set_channel (i32.const 2) (global.get $state))
        drop
        (call $log_i32 (i32.const 2) (global.get $state))
      )
    )
  )
)

