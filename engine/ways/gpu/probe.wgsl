// Кусок пробует сделать шаг: насколько он при этом зашёл бы в стенку, в каких местах и за что там цепляется.
// Опора ищется с запасом SKIN: лежащий на ней, хоть и не заходит в неё сам, всё равно на ней лежит, и то, что давит на него сверху, должно до неё дойти.
override task = 0;
@group(0) @binding(7) var<storage, read_write> shape: array<vec4f>;
// Насколько поверхность тела у этой частицы выступает от её середины вдоль оси a в сторону up, клеток. Стенки касается поверхность, а не середина частицы.
// Это точка самой грани. Что частица – кубик, считать нельзя: застывшие лежат не рядами.
fn juts(p: u32, a: u32, up: f32) -> f32 { let f = shape[p * FACET]; let l = length(f.xyz); if (l == 0) { return 0f; } return max(up * f[a] / l * f.w / world.size, 0f); }
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; let who = piece(p); if (who <= 0) { return; }
  let r = u32(who - 1); let o = origin(r); let at = vector(r, COM); let x = place[p].xyz; let arm = x / world.size - o - at;
  let own = (o + at + vector(r, SPEED) + turned(arm, vector(r, SPIN))) * world.size; var m = mixes[p];
  for (var up = 0u; up < 2u; up++) {
    let way = select(-1f, 1f, up == 1);
    for (var a = 0u; a < 3u; a++) {
      let juts_ = juts(p, a, way); var to = own + way * select(SKIN, 0f, task == 1) * world.size; to[a] += way * juts_ * world.size; let t = travel(x, to - x); var spot_ = arm; spot_[a] += way * juts_;
      let deep = (to[a] - t.at[a]) / world.size; if (abs(deep) <= 0.0001 || (deep > 0) != (up == 1)) { continue; } let side = a * 2u + up;
      if (task == 1) { atomicMax(&clump[body(r, HIT + side)], i32(min(abs(deep), 4f) * HITS)); continue; }
      // Стенка, в которую упёрлась: соседняя клетка в ту сторону.
      var c = cellOf(t.at); if (deep > 0) { c[a] = min(c[a] + 1u, world.cells[a] - 1u); } else { c[a] = max(c[a], 1u) - 1u; }
      let k = body(r, SIDES + side * PRESSES); atomicAdd(&clump[k], 1); for (var b = 0u; b < 3u; b++) { atomicAdd(&clump[k + 1u + b], evened(spot_[b] * masses(), p + b)); }
      atomicAdd(&clump[k + 4u], i32(cling(&m) * bitcast<f32>(atomicLoad(&touch[grips(node(c))])) * HITS));
      let b = arm[(a + 1u) % 3u]; let d = arm[(a + 2u) % 3u]; let wide_ = vec3f(b * b, d * d, b * d); for (var n = 0u; n < 3u; n++) { atomicAdd(&clump[k + 5u + n], evened(wide_[n] * spreads(), p + 3u + n)); }
    }
  }
}
