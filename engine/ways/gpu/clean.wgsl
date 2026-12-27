@group(0) @binding(3) var<storage, read_write> pile: array<atomic<i32>>;
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; }
  let i = node(c);
  for (var k = 0u; k < 24u; k++) { atomicStore(&pile[i * 24u + k], 0); }
  for (var k = 0u; k < DENSE + 9u; k++) { atomicStore(&book[i * PAGE + k], 0); }
  atomicStore(&book[i * PAGE + SPACE], 0); atomicStore(&book[i * PAGE + TOUCHED], 0);
}
