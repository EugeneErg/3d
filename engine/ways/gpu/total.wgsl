// Смесь всего объёма – одна, температура тоже. Отсюда количество газа, а из него давление.
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c);
  if (before[i].w != AIR || label(i) != i32(i) + 1) { return; }
  var m = wholeOf(i);
  atomicStore(&pile[i * 24u + AMOUNT], i32(round(amountOf(&m, gasWarmth(&m)) * FINE)));
}
