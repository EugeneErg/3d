// Газ внутри жидкости едет вместе с ней и всплывает. Остальной пока лежит на месте: его поделит share.
fn part(i: u32, j: u32, f: f32) {
  if (f <= 0 || j == i) { return; }
  for (var k = 0u; k <= HEAT; k++) { let v = select(cells[i].body.kg[min(k, 7u)], cells[i].body.heat, k == HEAT); if (v != 0) { carry(i, BODY, j, BODY, k, v * f); } }
}
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c);
  if (before[i].w != LIQUID || owner(c, i) != NONE) { return; }
  var m = cells[i].body;
  if (molesOf(&m) <= 0) { return; }
  // У самой поверхности пузырь уже лопнул: газ уходит в тот объём, что над ней.
  for (var k = 0u; k < 6u; k++) {
    let j = beside(c, i, k); var n = c;
    if (j == i || before[j].w != LIQUID) { continue; }
    if (k < 3u) { n[k] -= 1u; } else { n[k - 3u] += 1u; }
    if (owner(n, j) != NONE) { part(i, j, 1f); return; }
  }
  let st = stride();
  let v = 0.5 * (flow[i].xyz + vec3f(flow[i + st.x].x, flow[i + st.y].y, flow[i + st.z].z)) + rise(pull((vec3f(c) + 0.5) * world.size));
  let way = v * world.dt / world.size; let all = abs(way.x) + abs(way.y) + abs(way.z);
  let go = way * min(1f, 0.9 / max(all, 0.0001)); let whole = seen[i].y;
  let most = max(abs(go.x), max(abs(go.y), abs(go.z)));
  for (var a = 0u; a < 3u; a++) {
    let j = beside(c, i, select(a, a + 3u, go[a] > 0));
    if (j == i || before[j].w == SOLID) { continue; }
    // Последние крупицы уходят целиком, иначе они застряли бы навсегда.
    if (whole < 0.00001 && abs(go[a]) == most && most > 0) { part(i, j, 1f); return; }
    part(i, j, abs(go[a]));
  }
}
