// Трение, начало. Тереть надо то движение, которое будет: с тяжестью, натяжением и давлением. Давление берём прошлое, а разницу потом доделает push (Van Kan, 1986).
// Без него густое на стенке сползало бы не медленнее, чем успевает упасть за один шаг.
fn ownOf(i: u32) -> f32 { if (before[i].w != LIQUID || seen[i].z == 0) { return 0f; } var m = whose(cellAt(i)); if (massOf(&m) <= 0) { return 0f; } let all = blend(&m, denseWarmth(&m)); return all.viscosity / max(all.density, 1f); }
// Слой тоньше двух клеток: скорость в нём меняется по параболе, и двух точек мало. Точный ответ (Нуссельт, 1916; Пуазёйль): плёнку с открытым верхом держит filmed,
// щель шириной в клетку – каждая стенка как 6ν/h². Здесь – во сколько раз это больше ν/h². Тоньше одной частицы плёнки не бывает.
fn slimness(c: vec3i, across: f32) -> f32 {
  if (across == LIQUID) { return 0f; } if (across == SOLID) { return 6f; }
  return filmed(1f, clamp(flow[node(vec3u(c))].w, 1 / world.rest, 1f));
}
// Край лужи держится за стенку, пока его не толкнут сильнее порога (Furmidge, 1962). Сколько края проходит через грань – перепад намоченной доли стенки по её сторонам:
// так порог растёт плавно, а не скачком, когда вода заходит в клетку. Сколько скорости он удержит за шаг, м/с.
fn cling(q: vec3i, e: vec3i, a: u32) -> f32 {
  if (any(q - e < vec3i(0)) || any(q >= vec3i(world.cells)) || kind(q) == SOLID || kind(q - e) == SOLID) { return 0f; } let c = vec3u(q); let b = vec3u(q - e); let s = sole(c); if (!beside(c, s, a) || !beside(b, s, a)) { return 0f; }
  let i = node(c); let j = node(b); let one = max(flow[i].w, 0f); let two = max(flow[j].w, 0f); let wetter = abs(min(one * world.rest, 1f) - min(two * world.rest, 1f)); if (wetter == 0) { return 0f; }
  let edge = edging(select(b, c, one >= two)); return edged(edge.y * wetter, edge.z * (one + two) * world.size) * world.dt;
}
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; }
  let i = node(c); let q = vec3i(c); var hold = vec4f(0, 0, 0, ownOf(i)); var u = flow[i].xyz;
  for (var a = 0u; a < 3u; a++) {
    let e = along(a); if (ease[i][a] <= 0 || !(wet(q) || wet(q - e))) { continue; }
    let l = layer(q, a); if (shared_(i, a)) { u[a] = parted(c, i, a, u[a]) - lone(i, a); } else if (!l.firm) { u[a] -= pushedBy(i, a); } if (l.density == 0) { continue; }
    if (l.firm) { hold[a] = u[a]; u[a] = goes(c, u32(owner_(i) - 1), a, START); continue; } // тело идёт целиком: какой бы ни была эта грань, знает о ней haul
    var hard = 0f; var slim = 0f;
    for (var k = 0u; k < 12u; k++) {
      let b = k % 3u; if (b == a) { continue; } let o = select(-1, 1, (k / 3u) % 2u == 1u) * along(b); let c2 = select(q, q - e, k > 5u);
      if (kind(c2 + o) != SOLID || !wet(c2)) { continue; } hard += 1; slim = max(slim, slimness(c2, kind(c2 - o)));
    }
    // У края лужи на грань приходится полклетки воды и полклетки стенки: на килограмм трение то же, что в середине.
    if (hard > 0) { let own = select(ownOf(l.i), ownOf(l.j), seen[l.i].z == 0); let sides = f32(u32(wet(q)) + u32(wet(q - e))); hold[a] = hard / sides * l.density * max(grip(l, q, a, u[a], own), slim * own / world.size) * world.dt / world.size; }
    let most = cling(q, e, a); if (most > 0) { hold[a] += l.density * stuck(u[a], most); }
  }
  walls[i] = hold; before[i] = vec4f(u, before[i].w); flow[i] = vec4f(u, flow[i].w);
}
