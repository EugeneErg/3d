override again = 0u; // 1 – второй раз, только если что-то раскололось; 2 – посреди шагов, когда кто-то уехал дальше, чем для него искали
// Кто с кем может столкнуться за время ahead. Два тела разошлись, если одно целиком за какой-нибудь гранью другого.
fn beyond(a: Body, b: Body, far: f32) -> bool {
  let to = back(a.turn, b.at - a.at); for (var k = 0u; k < a.planes.y; k++) { let p = shape[a.planes.x + k]; if (dot(p.xyz, to) - p.w - a.round > far) { return true; } } return false;
}
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let i = id.x; let end = last(); if (i >= end || (again == 1 && atomicLoad(&crowd.broke) == 0)) { return; } atomicStore(&crowd.jolt[i * JOLT + 6u], 0); atomicStore(&crowd.jolt[i * JOLT + 7u], 0); let a = body[i]; if (a.alive == 0) { return; }
  atomicStore(&crowd.jolt[i * JOLT + 8u], i32(min((goes(a) + CLOSE * a.reach) * 1e6, 1e9)));
  for (var j = after(i); j < end; j = after(j)) {
    let b = body[j]; if (b.alive == 0 || (a.light == 0 && b.light == 0)) { continue; }
    let near = nearby(a, b);
    if (distance(a.at, b.at) > a.reach + b.reach + near || beyond(a, b, b.reach + near) || beyond(b, a, a.reach + near)) { continue; }
    let n = atomicAdd(&pairs.many, 1u); if (n < yard.room) { pairs.list[n] = Pair(i, j, 0u, 0f, 0f, array<u32, 3>()); }
  }
}
