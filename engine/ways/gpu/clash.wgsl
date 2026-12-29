// Где кусок касается другого куска. Каждая частица поверхности ищет чужую грань напротив себя: просвет – расстояние до неё минус то, насколько частица сама туда выступает.
@group(0) @binding(7) var<storage, read_write> shape: array<vec4f>;
const HALF = 0.25; // частица – кубик в полклетки
const BESIDE = 0.36; // дальше вбок грань уже не её: полдиагонали стороны
const NEAR_ = 1f; const SAME = 0.9;
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; let who = piece(p); if (who <= 0) { return; } let had = atomicExchange(&touch[note(p, WITH)], 0) > 0; if (weightOf(who) == 0) { return; }
  let own = shape[p * FACET]; let l = length(own.xyz); if (l == 0) { return; }
  let x = place[p].xyz / world.size; let c = vec3i(cellOf(place[p].xyz)); var least = BESIDE; var other = 0; var best = vec4f(0); var rough = 0f;
  for (var k = 0; k < 27; k++) {
    let q = c + vec3i(k % 3, (k / 3) % 3, k / 9) - 1; if (any(q < vec3i(0)) || any(q >= vec3i(world.cells))) { continue; }
    var j = atomicLoad(&touch[first(node(vec3u(q)))]);
    for (var n = 0; n < 64 && j > 0; n++) {
      let o = u32(j - 1); j = atomicLoad(&touch[note(o, 0u)]); if (mixes[o].apart == mixes[p].apart) { continue; }
      let face = shape[o * FACET]; let f = length(face.xyz); if (f == 0) { continue; } let his = piece(o); if (his == who || weightOf(his) == 0) { continue; }
      let out = face.xyz / f; let d = x - place[o].xyz / world.size; let far = dot(d, out); let aside = length(d - far * out); if (aside >= least) { continue; }
      let gap = far - face.w / world.size - select(HALF, own.w / world.size, dot(own.xyz / l, out) < -0.7); if (abs(gap) > NEAR_) { continue; }
      least = aside; other = his; best = vec4f(out, gap); var m = mixes[o]; rough = cling(&m);
    }
  }
  if (other == 0) { return; } let r = u32(who - 1); let t = u32(other - 1); var m = mixes[p];
  // Давнее касание начинает с прошлого толчка: иначе в стопке нажим каждый шаг заново доходил бы донизу.
  if (!had || dot(noted3(p, AWAY), best.xyz) < SAME) { write(p, LOADED, 0f); write3(p, HELD_, vec3f(0)); }
  atomicStore(&touch[touching(u32(atomicAdd(&touch[crowd_()], 1)))], i32(p)); atomicStore(&touch[note(p, WITH)], other); write3(p, AWAY, best.xyz); write(p, GAP, best.w); write(p, RUBS, rough * cling(&m)); write3(p, SPOT, x - best.xyz * HALF);
  atomicAdd(&clump[body(r, TOUCHES)], 1); atomicAdd(&clump[body(t, TOUCHES)], 1);
}
