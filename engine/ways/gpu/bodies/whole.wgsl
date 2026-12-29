// Весь мелкий шаг одной пачкой: те же дела в том же порядке, что по одному (strokes.ts), и ответ тот же до бита. Для мира, где тел немного: там дороже всего не счёт, а сами запуски.
override ROUNDS: u32; override LAST: u32; override AFTER: u32; const LANES = 64u;
fn bodies(l: u32, task: u32) { let n = last(); for (var i = l; i < n; i += LANES) { moved(i, task); } }
fn touches(l: u32, task: u32) { let n = many() * EACH; for (var k = l; k < n; k += LANES) { borne(k, task); } }
@compute @workgroup_size(LANES) fn main(@builtin(local_invocation_index) l: u32) {
  bodies(l, 0u); storageBarrier(); touches(l, 0u); storageBarrier(); bodies(l, 1u); storageBarrier();
  for (var r = 0u; r < ROUNDS + LAST; r++) { touches(l, select(1u, 3u, r >= ROUNDS)); storageBarrier(); bodies(l, 1u); storageBarrier(); }
  bodies(l, 2u); storageBarrier();
  for (var r = 0u; r < AFTER; r++) { touches(l, 2u); storageBarrier(); bodies(l, 1u); storageBarrier(); }
}
