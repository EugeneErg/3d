@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; }
  let i = node(c); let st = stride();
  for (var a = 0u; a < 3u; a++) { if (gale[i][a] > 0) { wind[i][a] -= gale[i][a] * (lift[i].x - lift[i - st[a]].x); } }
}
