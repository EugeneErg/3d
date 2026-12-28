// Какие места в клетках – один кусок. Соседние сцеплены, если были одним куском и прежде или если между ними только что застыло.
// Поэтому лежащие рядом куски остаются двумя, а замёрзшая между ними вода их сращивает; потерял перемычку – распался.
override task = 0;
fn name(n: u32) -> i32 { return atomicLoad(&clump[n]); }
fn top(start: i32) -> i32 { var v = start; for (var k = 0; k < 4096 && v > 0; k++) { let n = name(u32(v - 1)); if (n == v) { break; } v = n; } return v; }
fn join(one: u32, two: u32) {
  var p = i32(one) + 1; var q = i32(two) + 1;
  // Объединение под меньшим номером (Komura, 2015).
  for (var k = 0; k < 4096; k++) {
    p = top(p); q = top(q); if (p == q) { break; }
    let hi = max(p, q); let lo = min(p, q); let was = atomicMin(&clump[u32(hi - 1)], lo);
    if (was == hi) { break; } p = lo; q = was;
  }
}
fn bound(i: u32, s: u32, j: u32, t: u32) {
  let one = atomicLoad(&clump[slot(i, s * SEAT + KEY)]); let two = atomicLoad(&clump[slot(j, t * SEAT + KEY)]);
  if (one > 0 && two > 0 && (one == two || one == 1 || two == 1)) { join(slot(i, s * SEAT + NAME), slot(j, t * SEAT + NAME)); }
}
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; }
  let i = node(c);
  if (task == 0) { for (var k = 0u; k < STIFF; k++) { atomicStore(&clump[slot(i, k)], 0); } atomicStore(&touch[first(i)], 0); return; }
  if (any(c >= world.cells) || atomicLoad(&clump[slot(i, COUNT)]) == 0) { return; }
  for (var s = 0u; s < SEATS; s++) {
    let n = slot(i, s * SEAT + NAME); if (atomicLoad(&clump[slot(i, s * SEAT + KEY)]) == 0) { continue; }
    if (task == 1) { atomicStore(&clump[n], i32(n) + 1); continue; }
    if (task == 3) { atomicStore(&clump[n], top(name(n))); continue; }
    if (task == 4) { // корень получает строку в таблице
      if (name(n) != i32(n) + 1) { continue; } let r = u32(atomicAdd(&clump[body(BODIES, 0u)], 1)); if (r >= BODIES) { continue; }
      atomicStore(&clump[slot(i, s * SEAT + NUMBER)], i32(r) + 1); atomicStore(&clump[body(r, HOME)], i32(i)); continue;
    }
    for (var t = s + 1u; t < SEATS; t++) { bound(i, s, i, t); }
    // Соседи и наискосок: угловая частица повёрнутого куска касается своих только ребром клетки.
    for (var k = 0; k < 13; k++) {
      let q = vec3i(c) + vec3i(k % 3, (k / 3) % 3, k / 9) - 1; if (any(q < vec3i(0)) || any(q >= vec3i(world.cells))) { continue; }
      let j = node(vec3u(q)); if (atomicLoad(&clump[slot(j, COUNT)]) == 0) { continue; } for (var t = 0u; t < SEATS; t++) { bound(i, s, j, t); }
    }
  }
}
