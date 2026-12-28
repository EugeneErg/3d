// Сетка возвращает движение частицам, и они едут. Стенки не пускают. Частица над поверхностью – брызга: летит сама.
@group(0) @binding(2) var<storage, read_write> motion: array<vec4f>;
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
// Скорость сетки в точке.
fn stream(x: vec3f) -> vec3f {
  var v = vec3f(0);
  for (var c = 0u; c < 3u; c++) {
    let s = spot(x, c);
    for (var k = 0u; k < 8u; k++) { let o = corner(k); v[c] += share(o, s.part) * flow[node(s.base + o)][c]; }
  }
  return v;
}
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> mixes: array<Mix>;
// Скорость, которую кусок получил в месте своей частицы. Сетке верим на гранях, где есть жидкость и нет стенки; на остальных кусок
// продолжает своё движение: пустота его не держит, а стенку он встретит сам (meet).
fn nudged(p: u32, x: vec3f, c: u32, own: f32) -> f32 {
  let s = spot(x, c); let row = motion[p * 3u + c]; var v = 0f;
  for (var k = 0u; k < 8u; k++) {
    let o = corner(k); let i = node(s.base + o); let j = i - min(stride()[c], i);
    let known = (before[i].w == LIQUID || before[j].w == LIQUID) && before[i].w != SOLID && before[j].w != SOLID;
    v += share(o, s.part) * select(row.x + world.size * dot(row.yzw, vec3f(o) - s.part) + own, flow[i][c], known);
  }
  return v;
}
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x;
  if (p >= world.count || place[p].y < -500) { return; }
  // Твёрдое едет целым куском: его повезёт carry. Здесь оно только узнало, как его толкнули.
  var m = mixes[p]; if (stands(&m)) { let g = pull(place[p].xyz) * world.dt; for (var c = 0u; c < 3u; c++) { motion[p * 3u + c].x = nudged(p, place[p].xyz, c, g[c]); } return; }
  let x = place[p].xyz; var v = vec3f(0); let deep = inside(x); let own = pull(x) * world.dt;
  for (var c = 0u; c < 3u; c++) {
    let s = spot(x, c);
    var now = 0f; var slope = vec3f(0);
    for (var k = 0u; k < 8u; k++) {
      let o = corner(k); let i = node(s.base + o); let u = flow[i][c];
      let w = mix(1 - s.part, s.part, vec3f(o)); let sign = vec3f(o) * 2 - 1;
      now += w.x * w.y * w.z * u;
      slope += u * sign * vec3f(w.y * w.z, w.x * w.z, w.x * w.y);
    }
    v[c] = mix(motion[p * 3u + c].x + own[c], now, deep);
    motion[p * 3u + c] = vec4f(v[c], slope / world.size * deep);
  }
  // Едем со скоростью середины пути, а не начала: иначе в каждом повороте частицу относило бы наружу.
  let way = mix(v, stream(travel(x, v * 0.5 * world.dt).at), deep);
  let t = travel(x, way * world.dt);
  for (var c = 0u; c < 3u; c++) { if (t.hit[c] != 0u) { motion[p * 3u + c].x = 0; } }
  place[p] = vec4f(settleAt(t.at), length(v));
}
