// Трение, начало. Тереть надо то движение, которое будет: с тяжестью, натяжением и давлением. Давление берём прошлое, а разницу потом доделает push (Van Kan, 1986).
// Без него густое на стенке сползало бы не медленнее, чем успевает упасть за один шаг.
fn ownOf(i: u32) -> f32 { if (before[i].w != LIQUID || seen[i].z == 0) { return 0f; } var m = poured(i); let all = blend(&m, told(i, WARMTH)); return all.viscosity / max(all.density, 1f); }
// Слой тоньше двух клеток: скорость в нём меняется по параболе, и двух точек мало. Точный ответ (Нуссельт, 1916; Пуазёйль): плёнку с открытым верхом держит filmed,
// щель шириной в клетку – каждая стенка как 6ν/h². Здесь – во сколько раз это больше ν/h². Тоньше одной частицы плёнки не бывает.
fn slimness(c: vec3i, across: f32) -> f32 {
  if (across == LIQUID) { return 0f; } if (across == SOLID) { return 6f; }
  return filmed(1f, clamp(flow[node(vec3u(c))].w, 1 / world.rest, 1f));
}
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; }
  let i = node(c); let q = vec3i(c); var hold = vec4f(0, 0, 0, ownOf(i)); var u = flow[i].xyz;
  for (var a = 0u; a < 3u; a++) {
    let e = along(a); if (ease[i][a] <= 0 || !(wet(q) || wet(q - e))) { continue; }
    u[a] -= pushedBy(i, a); let l = layer(q, a); if (l.firm || l.density == 0) { continue; }
    var hard = 0f; var slim = 0f;
    for (var k = 0u; k < 12u; k++) {
      let b = k % 3u; if (b == a) { continue; } let o = select(-1, 1, (k / 3u) % 2u == 1u) * along(b); let c2 = select(q, q - e, k > 5u);
      if (kind(c2 + o) != SOLID || !wet(c2)) { continue; } hard += 1; slim = max(slim, slimness(c2, kind(c2 - o)));
    }
    if (hard > 0) { let own = select(ownOf(l.i), ownOf(l.j), seen[l.i].z == 0); hold[a] = 0.5 * hard * l.density * max(grip(l, q, a, u[a], own), slim * own / world.size) * world.dt / world.size; }
  }
  walls[i] = hold; before[i] = vec4f(u, before[i].w); flow[i] = vec4f(u, flow[i].w);
}
