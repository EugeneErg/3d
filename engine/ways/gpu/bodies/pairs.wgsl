override again = false; // второй раз за поиск – только если что-то раскололось
// Кто с кем может столкнуться за время ahead. Два тела разошлись, если одно целиком за какой-нибудь гранью другого.
fn beyond(a: Body, b: Body, far: f32) -> bool {
  let to = back(a.turn, b.at - a.at); for (var k = 0u; k < a.planes.y; k++) { let p = shape[a.planes.x + k]; if (dot(p.xyz, to) - p.w - a.round > far) { return true; } } return false;
}
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let i = id.x; let end = last(); if (i >= end || (again && atomicLoad(&crowd.broke) == 0)) { return; } atomicStore(&crowd.jolt[i * JOLT + 6u], 0); atomicStore(&crowd.jolt[i * JOLT + 7u], 0); let a = body[i]; if (a.alive == 0) { return; }
  for (var j = after(i); j < end; j = after(j)) {
    let b = body[j]; if (b.alive == 0 || (a.light == 0 && b.light == 0)) { continue; }
    let near = (length(a.speed - b.speed) + yard.tug * yard.ahead) * yard.ahead + CLOSE * min(a.reach, b.reach);
    if (distance(a.at, b.at) > a.reach + b.reach + near || beyond(a, b, b.reach + near) || beyond(b, a, a.reach + near)) { continue; }
    let n = atomicAdd(&pairs.many, 1u); if (n < yard.room) { pairs.list[n] = Pair(i, j, 0u, 0f); }
  }
}
