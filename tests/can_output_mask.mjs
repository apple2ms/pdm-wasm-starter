// Run the actual compiled WASM with mock firmware imports (no hardware writes).
import {readFileSync} from 'node:fs';
import assert from 'node:assert/strict';
let instance, mask = 0, age = 0, main = 1, id = 0x600, badVersion = false, short = false;
const requests = Array(13).fill(-1);
const mod = await WebAssembly.instantiate(readFileSync(new URL('../build/can_output_mask.wasm', import.meta.url)), {env: {
  pdm_read_snapshot(ptr, size) {
    assert.equal(size, 563);
    const v = new DataView(instance.exports.memory.buffer, ptr, size);
    new Uint8Array(v.buffer, ptr, size).fill(0);
    v.setUint16(0, badVersion ? 99 : 1, true); v.setUint16(2, size, true);
    v.setUint8(8, main);
    for (let ch=0; ch<=12; ch++) v.setInt8(17+ch, requests[ch]);
    v.setUint32(503, id, true); v.setInt32(523, mask*1000, true); v.setUint32(543, age, true);
    return short ? 8 : size;
  },
  pdm_set_channel(ch, on) {
    assert.ok(ch>=1 && ch<=12); assert.ok(on===0 || on===1);
    if (on && !main) return -2;
    requests[ch] = on; return 0;
  }
}});
instance = mod.instance;
const tick = () => instance.exports.on_tick(50);
const expect = desired => {
  tick();
  for (let ch=1; ch<=12; ch++) assert.equal(requests[ch], (desired>>(ch-1))&1, `CH${ch}`);
};
expect(0);
for (let ch=1; ch<=12; ch++) { mask=1<<(ch-1); expect(mask); }
mask=0xFFF; expect(mask);
age=500; expect(mask); age=501; expect(0);
age=0; expect(mask);
main=0; expect(0); main=1; expect(mask);
id=0x601; expect(0); id=0x600; expect(mask);
mask=0x1000; expect(0); mask=-1; expect(0);
mask=0x801; expect(mask);
badVersion=true; expect(0); badVersion=false; expect(mask);
short=true; expect(0); short=false; expect(mask);
mask=0; expect(0);
console.log('PASS: 12 independent bits, all/zero, timeout boundary/recovery, main power, wrong ID, invalid value and snapshot.');
