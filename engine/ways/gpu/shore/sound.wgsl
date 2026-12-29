// Ставит точку: ящик вокруг тела разделён поровну, и точка отвечает за ту часть своей доли, что внутри тела, и стоит в её середине.
const TRIES = 4; // проб вдоль стороны доли
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; if (p >= points.many) { return; } var lo = 0u; var hi = STARTS - 1u;
  while (hi - lo > 1u) { let mid = (lo + hi) / 2u; if (points.from_[mid] <= p) { lo = mid; } else { hi = mid; } }
  let b = bodies[lo]; let c = crateOf(b); let k = p - points.from_[lo]; let e = (c.high - c.low) / vec3f(c.parts); let from_ = c.low + e * vec3f(vec3u(k % c.parts.x, (k / c.parts.x) % c.parts.y, k / (c.parts.x * c.parts.y)));
  var sum = vec3f(0); var in_ = 0f;
  for (var n = 0; n < TRIES * TRIES * TRIES; n++) {
    let x = from_ + e * (vec3f(vec3i(n % TRIES, (n / TRIES) % TRIES, n / (TRIES * TRIES))) + 0.5) / f32(TRIES); var far = length(x) - b.round;
    if (b.planes.y > 0) { far = -1e9; for (var f = 0u; f < b.planes.y; f++) { let s = shape[b.planes.x + f]; far = max(far, dot(s.xyz, x) - s.w - b.round); } }
    if (far <= 0) { sum += x; in_ += 1; }
  }
  let bulk = in_ / f32(TRIES * TRIES * TRIES) * e.x * e.y * e.z / grainBulk(); points.list[p] = Point(select(from_ + e / 2, sum / max(in_, 1f), in_ > 0), bulk, lo); atomicAdd(&clump[body(lo, BULKS)], i32(bulk * STAMP));
}
