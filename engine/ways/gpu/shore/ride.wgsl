// Частица тепла едет с телом: стоит на своём месте в нём. Растаяла – дальше она вода, и скорость у неё та, с какой ехало тело.
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; if (p >= points.many) { return; } let q = points.list[p]; if (q.mate == NONE) { return; } let i = q.mate;
  if (q.who == NONE) { mixes[i].apart = 0; points.list[p].mate = NONE; return; } // тела больше нет
  let h = hulks[q.who]; let far = turned(h.turn, q.at); let v = h.speed + cross(h.spin, far); let w = h.spin; place[i] = vec4f(h.at + far, length(v));
  motion[i * 3u] = vec4f(v.x, 0, -w.z, w.y); motion[i * 3u + 1u] = vec4f(v.y, w.z, 0, -w.x); motion[i * 3u + 2u] = vec4f(v.z, -w.y, w.x, 0);
  var m = mixes[i]; let t = denseWarmth(&m);
  if (stands(&m)) { mixes[i].apart = 1; told.state[p] = vec2f(ownBulk(&m, t), t); return; }
  mixes[i].apart = 0; points.list[p].mate = NONE; points.list[p].bulk = 0; told.state[p] = vec2f(-1, 0);
}
