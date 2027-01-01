// Два списка: плитки с жидкостью и плитки с запертым газом. work – сколько их, прямо для видеокарты.
@group(0) @binding(2) var<storage, read_write> work: array<atomic<u32>>;
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) t: vec3u) {
  let g = tileGrid();
  if (any(t >= g)) { return; }
  var wet = false; var shut = false;
  for (var k = 0u; k < 128u; k++) {
    let c = t * TILE + vec3u(k & 7u, (k >> 3u) & 3u, k >> 5u);
    if (any(c >= world.cells)) { continue; }
    let i = node(c); let me = before[i].w;
    wet = wet || me == LIQUID;
    // Плитке за водой принадлежит грань между ними.
    for (var a = 0u; a < 3u; a++) { wet = wet || (c[a] > 0 && before[i - stride()[a]].w == LIQUID); } shut = shut || (me == AIR && label(i) > 0);
  }
  let n = t.x + g.x * (t.y + g.y * t.z);
  if (wet) { tiles[atomicAdd(&work[0], 1u)] = n; }
  if (shut) { tiles[tileCount() + atomicAdd(&work[3], 1u)] = n; }
}
