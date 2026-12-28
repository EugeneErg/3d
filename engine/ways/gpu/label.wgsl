override task = 0;
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; }
  let i = node(c);
  if (task == 0) { for (var k = 0u; k < WIDTH; k++) { if (k < STIFF || k > STIFF + 2u) { atomicStore(&clump[slot(i, k)], 0); } } return; }
  if (any(c >= world.cells) || atomicLoad(&clump[slot(i, COUNT)]) == 0) { return; }
  if (task == 1) { atomicStore(&clump[slot(i, NAME)], i32(i) + 1); return; }
  if (task == 3) { atomicStore(&clump[slot(i, NAME)], top(number(i))); return; }
  // Соединить соседние клетки под меньшим номером (Komura, 2015).
  for (var a = 0u; a < 3u; a++) {
    if (c[a] == 0u) { continue; }
    let j = i - stride()[a]; if (atomicLoad(&clump[slot(j, COUNT)]) == 0) { continue; }
    var p = i32(i) + 1; var q = i32(j) + 1;
    for (var k = 0; k < 4096; k++) {
      p = top(p); q = top(q); if (p == q) { break; }
      let hi = max(p, q); let lo = min(p, q); let was = atomicMin(&clump[slot(u32(hi - 1), NAME)], lo);
      if (was == hi) { break; } p = lo; q = was;
    }
  }
}
