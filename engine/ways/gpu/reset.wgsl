@group(0) @binding(2) var<storage, read_write> work: array<atomic<u32>>;
@compute @workgroup_size(1) fn main() {
  for (var k = 0u; k < 6u; k++) { atomicStore(&work[k], select(1u, 0u, k % 3u == 0u)); }
}
