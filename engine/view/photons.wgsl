// Карта света: лучи от источника идут сквозь мир тем же путём, что и взгляд, и ложатся туда, где кончились.
// Каждый вышел из своей точки поверхности источника, поэтому край тени размыт ровно настолько, насколько источник велик и близок.
@group(0) @binding(7) var<storage, read_write> heap: array<atomic<u32>>; // по шесть на клетку карты: два слоя, три цвета
@group(0) @binding(8) var<storage, read_write> first: array<f32>; // см. nearest
override task: u32;
const ONE = 1024f;
fn start(id: vec2u, from_: vec2f, jog: vec2f) -> array<vec3f, 2> {
  let q = ((vec2f(id) + 0.5 + jog) / eye.rays * 2 - 1) * eye.wide; let o = eye.middle + eye.side * q.x + eye.over * q.y;
  let d = normalize((eye.side * q.x + eye.over * q.y) * eye.near - eye.to - (eye.side * from_.x + eye.over * from_.y) * eye.half);
  return array<vec3f, 2>(o - d * min(2.5 * eye.wide, 0.95 / max(eye.near, 1e-9)), d);
}
fn lay(q: vec2i, layer: u32, c: vec3f) {
  if (any(q < vec2i(0)) || any(q >= vec2i(i32(eye.rays)))) { return; }
  let i = (u32(q.x) + u32(eye.rays) * u32(q.y)) * 6u + layer * 3u; for (var k = 0u; k < 3u; k++) { atomicAdd(&heap[i + k], u32(c[k] * ONE + 0.5)); }
}
@compute @workgroup_size(8, 8) fn main(@builtin(global_invocation_id) id: vec3u) {
  let n = u32(eye.rays); if (id.x >= n || id.y >= n) { return; } let i = id.x + n * id.y; left = vec3f(1); gathers = false;
  if (task == 0u) {
    // Первое непрозрачное по прямой.
    let s = start(id.xy, vec2f(0), vec2f(0)); var x: vec3f;
    if (eye.dark > 0) { x = travel(s[0], s[1], false, 4).x; } else { x = s[0] + s[1] * stops(s[0], s[1]).t; }
    first[i] = min(mark(x).deep, 1e4); return;
  }
  // За кадр идёт каждый четвёртый луч: два на два соседних по очереди.
  let turnOf = u32(eye.beat) % 4u; let id2 = id.xy * 2u + vec2u(turnOf & 1u, turnOf >> 1u); if (any(id2 >= vec2u(n))) { return; }
  // Шестнадцать соседних лучей берут шестнадцать разных точек поверхности источника, ровно по его кругу (Vogel, 1979).
  let k = f32((id2.x & 3u) * 4u + ((id2.y & 3u) * 7u + (id2.x & 3u) * 2u) % 4u) + 0.5; let turn = (k + eye.beat * 16) * 2.39996; let jog = fract(eye.beat * vec2f(0.7549, 0.5698)) - 0.5; // кадры сдвинуты ровно (Roberts, 2018)
  let s = start(id2, sqrt(k / 16) * vec2f(cos(turn), sin(turn)), jog); let e = travel(s[0], s[1], true, 5); if (e.which == -2) { return; }
  let m = mark(e.x); if (any(m.uv <= vec2f(0)) || any(m.uv >= vec2f(1))) { return; }
  let g = m.uv * eye.rays - 0.5; let b = floor(g); let f = g - b; let own = vec2u(m.uv * eye.rays); let at = own.x + n * own.y; let step = 4 * eye.wide / eye.rays + 0.001;
  for (var c = 0; c < 4; c++) { let o = vec2f(f32(c & 1), f32(c >> 1)); let w = mix(1 - f, f, o); let c3 = left * w.x * w.y;
    if (m.deep <= first[at] + step) { lay(vec2i(b + o), 0u, c3); } if (m.deep > first[at + 4 * n * n] + BEHIND * eye.wide / eye.rays) { lay(vec2i(b + o), 1u, c3); }
  }
}
