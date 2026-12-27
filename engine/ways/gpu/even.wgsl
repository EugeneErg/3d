// Давление прошлого шага у объёма одно на все его клетки.
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c);
  if (before[i].w != AIR || label(i) <= 0) { return; }
  let r = u32(label(i) - 1);
  press[i] = sum(r, LAST) * 16 / max(sum(r, VOLUME), 0.001);
}
