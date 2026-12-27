@group(0) @binding(3) var<storage, read_write> pile: array<atomic<i32>>;
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; }
  for (var k = 0u; k < 16u; k++) { atomicStore(&pile[node(c) * 16u + k], 0); }
}
