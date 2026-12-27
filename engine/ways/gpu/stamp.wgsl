// Пузырь занимает место: каждая клетка узнаёт, какая её доля занята.
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let n = id.x;
  if (n >= MANY || bubbles[n].alive == 0) { return; }
  let b = bubbles[n]; let s = world.size; let half = min(i32(ceil(b.r / s + 0.5)), 5); let mid = vec3i(cellOf(b.at));
  let whole = 4.18879 * pow(b.r / s, 3f); var sum = 0f;
  for (var turn = 0; turn < 2; turn++) {
    for (var z = -half; z <= half; z++) { for (var y = -half; y <= half; y++) { for (var x = -half; x <= half; x++) {
      let c = mid + vec3i(x, y, z);
      if (any(c < vec3i(0)) || any(c >= vec3i(world.cells))) { continue; }
      let i = node(vec3u(c));
      if (before[i].w != LIQUID) { continue; }
      let w = clamp(b.r / s + 0.5 - distance((vec3f(c) + 0.5) * s, b.at) / s, 0f, 1f) + select(0f, 0.001, all(c == mid));
      if (turn == 0) { sum += w; } else { atomicAdd(&book[i * PAGE + SPACE], i32(whole * w / sum * 65536f)); }
    } } }
    if (sum <= 0) { return; }
  }
}
