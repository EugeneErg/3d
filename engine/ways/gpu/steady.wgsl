// Ветер там, где газ не считаем: всюду, где воздух, он такой же, как снаружи.
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; }
  let i = node(c); var v = vec3f(0);
  for (var a = 0u; a < 3u; a++) { if (c[a] == 0u) { continue; } let j = i - stride()[a]; if (gassy(before[i].w) && gassy(before[j].w)) { v[a] = world.wind[a]; } }
  wind[i] = vec4f(v, 0);
}
