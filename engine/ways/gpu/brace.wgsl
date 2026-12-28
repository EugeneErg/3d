// Насколько грань поддаётся давлению: жидкость сама по себе, кусок – по своей плотности, приросший – совсем нет.
@group(0) @binding(6) var<storage, read_write> ease: array<vec4f>;
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); if (owner_(i) == 0) { return; }
  for (var a = 0u; a < 3u; a++) { let w = part(c, i, a); if (w > 0 && ease[i][a] > 0) { ease[i][a] = mix(ease[i][a], 1 / weightOf(owner_(i)), w); } }
}
