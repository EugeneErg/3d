// Соединить соседние объёмы под меньшим номером (Komura, 2015).
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); let me = before[i].w;
  if (!gassy(me)) { return; }
  for (var a = 0u; a < 3u; a++) {
    let j = beside(c, i, a);
    if (j == i || !gassy(before[j].w)) { continue; }
    var p = i32(select(i + 1u, 0u, me == OUTSIDE)); var q = i32(select(j + 1u, 0u, before[j].w == OUTSIDE));
    for (var k = 0; k < 4096; k++) {
      p = root(p); q = root(q);
      if (p == q) { break; }
      let hi = max(p, q); let lo = min(p, q);
      let was = atomicMin(&pile[u32(hi - 1) * PILE + LABEL], lo);
      if (was == hi) { break; }
      p = lo; q = was;
    }
  }
}
