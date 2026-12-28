// Таблица кусков начинается заново.
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  if (id.x > BODIES) { return; } for (var k = 0u; k < ROW && (id.x < BODIES || k == 0u); k++) { atomicStore(&clump[body(id.x, k)], 0); }
}
