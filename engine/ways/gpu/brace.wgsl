// Насколько кусок поддаётся давлению: тяжёлый меньше, приросший и тот, что держат, – совсем нет.
@group(0) @binding(6) var<storage, read_write> ease: array<vec4f>;
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c);
  for (var a = 0u; a < 3u; a++) {
    if (c[a] == 0u || ease[i][a] == 0) { continue; }
    let part = edge(c, i, a); if (part == 0) { continue; }
    ease[i][a] *= mix(1f, between(seen[i].z, seen[i - stride()[a]].z) / weightAt(keeper(c, i, a)), part);
  }
}
