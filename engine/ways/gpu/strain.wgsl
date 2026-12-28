// Лёгкость граней и сколько газа клетке надо выпустить: нагрелся или прибавилось пара – ему тесно.
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; }
  let i = node(c); var e = vec3f(0); let st = stride();
  for (var a = 0u; a < 3u; a++) {
    if (c[a] == 0u) { continue; }
    let j = i - st[a]; let mine = before[i].w; let his = before[j].w;
    // Край крышки: сверху стенка, но в ней щель.
    if (a == 1u && mine == SOLID && his == AIR) { e[a] = select(0f, 1e-7, wind[i].y != 0); continue; } // поток уже известен, давление его не меняет
    if (!gassy(mine) || !gassy(his) || (mine == OUTSIDE && his == OUTSIDE)) { continue; }
    e[a] = calm() / max(0.5 * (lift[i].y + lift[j].y), 1e-4);
  }
  gale[i] = vec4f(e, 0);
  if (before[i].w != AIR || any(c >= world.cells)) { lift[i].x = 0; return; }
  // Давление всего объёма: открытого – наружное, запертого – сколько газа на сколько места.
  var p = world.outside; let w = whole(i);
  if (w.y > 0 && w.z == 0) { p = w.x / w.y; }
  // В запертом объёме важны только разности. Общая прибавка копилась бы из шага в шаг и выстрелила бы, когда он откроется.
  if (w.y > 0) { lift[i].x = 0; }
  let has = lift[i].z; let needs = seen[i].y / max(p, 0.0001);
  var d = -clamp(HASTE * (needs - has), -0.5, 1f) * world.size / world.lapse;
  d += wind[i + st.x].x - wind[i].x + wind[i + st.y].y - wind[i].y + wind[i + st.z].z - wind[i].z;
  gale[i].w = d;
}
