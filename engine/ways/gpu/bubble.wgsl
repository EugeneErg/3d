// Газ внутри жидкости едет вместе с ней и всплывает. Остальной пока лежит на месте: его поделит share.
fn move3(j: u32, a: vec3i) { atomicAdd(&pile[j * 24u + INFLUX], a.x); atomicAdd(&pile[j * 24u + OWN], a.y); atomicAdd(&pile[j * 24u + VAPOUR], a.z); }
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); let me = before[i].w;
  if (me == SOLID) { return; }
  let have = vec3f(room[i].y, gas[i].xy);
  let r = f32((bitcast<u32>(have.x) * 2654435761u + i * 40503u) >> 16u) / 65536f;
  var rest = vec3i(floor(have * FINE + r));
  if (me == LIQUID && owner(c, i) == NONE) {
    // У самой поверхности пузырь уже лопнул: газ уходит в тот объём, что над ней.
    for (var k = 0u; k < 6u; k++) {
      let j = beside(c, i, k); var n = c;
      if (j == i || before[j].w != LIQUID) { continue; }
      if (k < 3u) { n[k] -= 1u; } else { n[k - 3u] += 1u; }
      if (owner(n, j) != NONE) { move3(j, rest); return; }
    }
    let st = stride();
    let v = 0.5 * (flow[i].xyz + vec3f(flow[i + st.x].x, flow[i + st.y].y, flow[i + st.z].z)) + rise(pull((vec3f(c) + 0.5) * world.size));
    let way = v * world.dt / world.size; let all = abs(way.x) + abs(way.y) + abs(way.z);
    let part = way * min(1f, 0.9 / max(all, 0.0001));
    let whole = vec3f(rest); let most = max(abs(part.x), max(abs(part.y), abs(part.z)));
    for (var a = 0u; a < 3u; a++) {
      let j = beside(c, i, select(a, a + 3u, part[a] > 0));
      if (j == i || before[j].w == SOLID) { continue; }
      // Главное направление округляем вверх: иначе последние крупицы застряли бы навсегда.
      let out = min(rest, vec3i(whole * abs(part[a]) + select(0f, 0.999, abs(part[a]) == most && most > 0)));
      move3(j, out); rest -= out;
    }
  }
  move3(i, rest);
}
