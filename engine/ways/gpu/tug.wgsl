override task = 0;
// Слой жидкости со скоростью u связан с гранью a клетки o, которая принадлежит телу: говорим ему, как крепко (t) и насколько слой его обогнал.
fn say(o: vec3i, a: u32, u: f32, t: f32) {
  let i = node(vec3u(o)); let r = u32(owner_(i) - 1); let tied = t * world.rest; let miss = tied * (u - flow[i][a]) * world.dt / world.size;
  var x = vec3f(o) + 0.5; x[a] -= 0.5; var way = vec3f(0); way[a] = 1; let j = cross(x - origin(r) - vector(r, COM), way) / REACH; add(r, a, tied); add(r, 3u + a, miss);
  for (var k = 0u; k < 3u; k++) { if (j[k] != 0) { add(r, 6u + k, miss * j[k]); add(r, 9u + k, tied * j[k] * j[k]); let l = (k + 1u) % 3u; if (j[l] != 0) { add(r, 12u + k, tied * j[k] * j[l]); } } }
}
fn body_(o: vec3i, a: u32) -> bool { let l = layer(o, a); return l.firm && l.density != HEAVY; }
// Слой – грань a клетки q. Связи те же, что у него самого в shear: вбок и вдоль хода.
fn tell(c: vec3u, i: u32, a: u32) {
  let q = vec3i(c); let e = along(a); if (ease[i][a] <= 0 || !(wet(q) || wet(q - e))) { return; } let me = layer(q, a); if (me.density == 0) { return; } let u = flow[i][a];
  if (me.firm) { if (me.density != HEAVY && shared_(i, a)) { let was = walls[i][a]; let dense = thinner(i, a); if (dense > 0) { say(q, a, was, dense * rest_(i, a) * held_(i, a, was - before[i][a])); } } return; }
  for (var n = 0u; n < 6u && wet(q) && wet(q - e); n++) {
    let b = n % 3u; if (b == a) { continue; } let o = q + select(-along(b), along(b), n > 2u); if (!(wet(o) && wet(o - e)) || !body_(o, a)) { continue; }
    say(o, a, u, tie(me, q, a, before[node(vec3u(o))][a] - before[i][a]));
  }
  for (var s = 0; s < 2; s++) { let o = select(q - e, q + e, s == 1); if (wet(select(q - e, q, s == 1)) && free(o, a) && body_(o, a)) { say(o, a, u, braced(me)); } }
}
// Грани тела едут, как выбрало тело.
fn follow(c: vec3u, i: u32, a: u32) { let q = vec3i(c); if (ease[i][a] > 0 && (wet(q) || wet(q - along(a))) && layer(q, a).firm) { flow[i][a] = goes(c, u32(owner_(i) - 1), a, HAUL); } }
@compute @workgroup_size(8, 4, 4) fn main(@builtin(workgroup_id) w: vec3u, @builtin(local_invocation_id) id: vec3u) {
  let c = tileAt(w.x) + id; if (any(c >= world.cells)) { return; } let i = node(c); if (owner_(i) == 0 && task == 1) { return; }
  for (var a = 0u; a < 3u; a++) { if (task == 0) { tell(c, i, a); } else { follow(c, i, a); } }
}
