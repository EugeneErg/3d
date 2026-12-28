// Давление толкает кусок: каждую его частицу – по её объёму, тем же весом, каким она заняла грани (stamp). Поэтому сколько получил кусок, столько потеряла вода,
// а у двух кусков на одной грани каждый получает своё.
@group(0) @binding(4) var<storage, read_write> press: array<f32>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> mixes: array<Mix>;
const FINELY = 131072f;
// Насколько давление перед гранью больше, чем за ней.
fn drop(c: vec3u, i: u32, a: u32) -> f32 {
  if (c[a] == 0u) { return 0f; } let j = i - stride()[a]; let wall = before[j].w == SOLID; if (wall == (before[i].w == SOLID)) { return select(press[j] - press[i], 0f, wall); }
  // Под кусок у самой стенки сетка не заглядывает, а вода туда затекает: плёнка тоньше клетки давит, как давила бы на этой глубине.
  // Но не сильнее, чем есть чем: сухой кусок на сухом дне снизу никто не толкает.
  let x = (vec3f(c) + 0.5) * world.size; var y = x; y[a] -= world.size; let deeper = (height(x) - height(y)) / world.size * world.dt * select(-1f, 1f, wall);
  return clamp(press[select(j, i, wall)], 0f, max(deeper, 0f)) * select(-1f, 1f, wall);
}
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; if (p >= world.count || place[p].y < -500 || mixes[p].apart == 0) { return; }
  let who = i32(mixes[p].apart); if (weightOf(who) == HEAVY) { return; } let r = u32(who - 1); let x = place[p].xyz; let far = x / world.size - origin(r) - vector(r, COM); var push = vec3f(0);
  for (var a = 0u; a < 3u; a++) {
    let s = spot(x, a);
    // Больше целой грани занять нельзя.
    for (var k = 0u; k < 8u; k++) { let q = foot(x, s, k, a); let i = node(q); push[a] += share(corner(k), s.part) * drop(q, i, a) / max(f32(atomicLoad(&clump[slot(i, TAKES + a)])) / (STAMP * world.rest), 1f); }
  }
  push *= mixes[p].part * world.dt / world.size * FINELY; let turn = cross(far, push);
  for (var b = 0u; b < 3u; b++) { atomicAdd(&clump[slot(r, LEAN + b)], i32(round(push[b]))); atomicAdd(&clump[slot(r, LEAN + 3u + b)], i32(round(turn[b]))); }
}
