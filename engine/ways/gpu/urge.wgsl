// Слой, пятое: собранный толчок – к скорости граней. Заодно накопитель обнуляется.
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; } let i = node(c); let j = i * PILE; atomicStore(&pile[j + LIQUIDS], 0); atomicStore(&pile[j + ROOMS], 0);
  for (var a = 0u; a < 3u; a++) { let m = atomicExchange(&pile[j + SHED + a], 0); let w = atomicExchange(&pile[j + LOAD + a], 0); if (w > 0) { flow[i][a] += f32(m) / f32(w); } }
}
