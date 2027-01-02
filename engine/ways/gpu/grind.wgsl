// Чьи зёрна в клетке: их трение друг о друга и о стенку, по массе. Книга – у того, кто спрашивает.
@group(0) @binding(3) var<storage, read_write> grit: array<vec4f>;
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; } let i = node(c); var m = whose(c); let all = massOf(&m); var mu = vec2f(0); if (all <= 0) { return; }
  for (var k = 0u; k < world.kinds; k++) { mu += max(m.kg[k], 0f) / all * vec2f(world.kind[k].heaps, world.kind[k].slides); }
  grit[i * 4u].w = mu.x; grit[i * 4u + 1u].w = mu.y;
}
