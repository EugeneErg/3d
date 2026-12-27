// Сколько жидкости втекает в объём при нынешнем давлении.
@compute @workgroup_size(8, 4, 4) fn main(@builtin(workgroup_id) w: vec3u, @builtin(local_invocation_id) id: vec3u) {
  let c = tileAt(tileCount() + w.x) + id;
  if (any(c >= world.cells)) { return; }
  let i = node(c); let me = before[i].w;
  if (me != AIR) { return; }
  let who = label(i);
  if (who <= 0) { return; }
  var push = 0f; var give = 0f; let st = stride();
  for (var a = 0u; a < 3u; a++) {
    if (c[a] > 0u && before[i - st[a]].w == LIQUID) { let e = ease[i][a]; push += flow[i][a] - e * (press[i] - press[i - st[a]]); give += e; }
    if (before[i + st[a]].w == LIQUID) { let e = ease[i + st[a]][a]; push -= flow[i + st[a]][a] - e * (press[i + st[a]] - press[i]); give += e; }
  }
  if (give > 0) { add(u32(who - 1), INFLUX, push); add(u32(who - 1), GIVE, give); }
}
