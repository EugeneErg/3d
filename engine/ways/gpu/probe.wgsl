// Кусок пробует сделать шаг: насколько он при этом зашёл бы в стенку, в каких местах и за что там цепляется.
override task = 0;
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; let who = piece(p); if (who <= 0) { return; }
  let r = u32(who - 1); let o = origin(r); let at = vector(r, COM); let x = place[p].xyz; let arm = x / world.size - o - at;
  let to = (o + at + vector(r, SPEED) + turned(arm, vector(r, SPIN))) * world.size; let t = travel(x, to - x); var m = mixes[p];
  for (var a = 0u; a < 3u; a++) {
    let deep = (to[a] - t.at[a]) / world.size; if (abs(deep) <= 0.0001) { continue; } let side = a * 2u + u32(deep > 0);
    if (task == 1) { atomicMax(&clump[body(r, HIT + side)], i32(min(abs(deep), 4f) * HITS)); continue; }
    // Стенка, в которую упёрлась: соседняя клетка в ту сторону.
    var c = cellOf(t.at); if (deep > 0) { c[a] = min(c[a] + 1u, world.cells[a] - 1u); } else { c[a] = max(c[a], 1u) - 1u; }
    let k = body(r, SIDES + side * PRESSES); atomicAdd(&clump[k], 1); for (var b = 0u; b < 3u; b++) { atomicAdd(&clump[k + 1u + b], even_(arm[b] * masses(), p + b)); }
    atomicAdd(&clump[k + 4u], i32(cling(&m) * bitcast<f32>(atomicLoad(&touch[grips(node(c))])) * HITS));
  }
}
