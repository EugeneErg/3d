// Сколько точек нужно каждому телу и с какой они начинаются.
@group(0) @binding(4) var<storage, read_write> works: array<u32, 3>;
@compute @workgroup_size(1) fn main() {
  let n = min(arrayLength(&bodies), STARTS - 1u); var sum = 0u;
  for (var i = 0u; i < n; i++) {
    points.from_[i] = sum; atomicStore(&clump[body(i, BULKS)], 0); let b = bodies[i]; if (!swims(b)) { continue; }
    let c = crateOf(b); sum += c.parts.x * c.parts.y * c.parts.z;
  }
  for (var i = n; i < STARTS; i++) { points.from_[i] = sum; }
  points.many = min(sum, arrayLength(&points.list)); points.lost = max(points.lost, sum - points.many);
  works[0] = (points.many + 63u) / 64u; works[1] = 1u; works[2] = 1u;
}
