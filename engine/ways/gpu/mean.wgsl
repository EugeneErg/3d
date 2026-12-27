// Температура клетки и насколько она легче холодной сплошной жидкости.
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); let me = before[i].w;
  if (me != LIQUID) { return; }
  let t = warmth(sum(i, HEAT) * 8 * 1000 / max(sum(i, MASS), 0.001));
  room[i].w = t;
  gas[i].z = clamp(world.swells * (t - world.melts) + room[i].z, 0.000001, 0.8);
}
