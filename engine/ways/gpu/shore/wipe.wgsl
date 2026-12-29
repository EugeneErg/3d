// Забываем, кто где стоял шаг назад. Поправка жёсткости остаётся: с неё начинает решатель.
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; } let i = node(c); for (var k = 0u; k < STIFF; k++) { atomicStore(&clump[slot(i, k)], 0); }
}
