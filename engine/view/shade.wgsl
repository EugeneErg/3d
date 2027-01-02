// Чем светится то, на что посмотрели. Свет источника берётся с карты: сколько его дошло – с тенями, цветом воды и бликами на дне.
@group(0) @binding(6) var lit: texture_2d_array<f32>; // слой 0 – первое непрозрачное на пути света, 1 – всё, что за ним; w – как далеко препятствие: у первого слоя ближайшее вокруг, у второго своё
struct Mark { uv: vec2f, deep: f32 }
fn mark(p: vec3f) -> Mark { let q = p - eye.middle; let deep = -dot(q, eye.to); let r = 1 + deep * eye.near; return Mark(vec2f(dot(q, eye.side), dot(q, eye.over)) / (r * eye.wide) * 0.5 + 0.5, deep); }
fn arrived(p: vec3f) -> vec3f {
  let m = mark(p); if (any(abs(m.uv - 0.5) > vec2f(0.46))) { return vec3f(1); } // по краю карты лучей не хватает, там препятствий уже нет
  // У каждой из четырёх соседних клеток карты свой ответ, перед препятствием точка или за ним, – иначе край тени лесенкой.
  let g = m.uv * eye.rays - 0.5; let b = floor(g); let f = g - b; let step = 4 * eye.wide / eye.rays + 0.001; var c = vec3f(0);
  for (var k = 0; k < 4; k++) {
    let o = vec2f(f32(k & 1), f32(k >> 1)); let w = mix(1 - f, f, o); let near = textureLoad(lit, vec2i(b + o), 0, 0); let far = textureLoad(lit, vec2i(b + o), 1, 0);
    // Вплотную за препятствием полутени нет: там либо свет, либо тень.
    c += w.x * w.y * select(select(near.rgb, vec3f(0), m.deep > far.w + step), far.rgb, m.deep > near.w + BEHIND * eye.wide / eye.rays);
  }
  return c;
}
// Не заслонено ли от источника непрозрачным: какая доля света дошла бы, будь всё остальное прозрачным.
fn bare(p: vec3f) -> f32 {
  let m = mark(p); if (any(abs(m.uv - 0.5) > vec2f(0.46))) { return 1f; } let g = m.uv * eye.rays - 0.5; let b = floor(g); let f = g - b; var c = 0f;
  for (var k = 0; k < 4; k++) { let o = vec2f(f32(k & 1), f32(k >> 1)); let w = mix(1 - f, f, o); c += w.x * w.y * select(1f, 0f, m.deep > textureLoad(lit, vec2i(b + o), 0, 0).w + 4 * eye.wide / eye.rays + 0.001); } return c;
}
// Свет со всех сторон: небо сверху и отсвет освещённого пола снизу. up – куда смотрит площадка: 1 – вверх, 0 – вбок.
fn about(p: vec3f, up: f32) -> vec3f { let s = toward(p); return mix(eye.floor * (shone(eye.glow, eye.half / s.w, s.y) + eye.dome), eye.dome, 0.5 + 0.5 * up); }
// Освещённость площадки: источник, небо сверху, отсвет пола снизу.
fn light(p: vec3f, n: vec3f) -> vec3f {
  let s = toward(p); return shone(eye.glow, eye.half / s.w, dot(n, s.xyz)) * arrived(p + n * 4 * eye.wide / eye.rays) + about(p, n.y);
}
fn ground(p: vec3f, d: vec3f) -> vec3f {
  // Линии плитки там, где точка экрана шире линии, сливаются в ровный цвет.
  let foot = footOf(length(p - eye.at)) / max(abs(normalize(p - eye.at).y), 0.05); let q = abs(fract(p.xz / eye.tile + 0.5) - 0.5) * eye.tile;
  let thin = 0.012 * eye.tile; let line = max(1 - smoothstep(thin, thin + foot, q.x), 1 - smoothstep(thin, thin + foot, q.y)) * min(1f, 2 * thin / foot + 0.1);
  return light(p, vec3f(0, 1, 0)) * eye.floor * (1 - 0.35 * line) / PI;
}
fn solid(i: i32, p: vec3f, d: vec3f, n: vec3f) -> vec3f {
  if (i == -1) { return ground(p, d); } let rest = dusty(p, n); // и слой того, что на стенку село
  return mix(grainOf(u32(bars[i].eats.w), bars[i].tint.rgb, p - bars[i].low.xyz, footOf(length(p - eye.at))), rest.rgb, rest.w) * light(p, n) / PI;
}
// Короткий взгляд для отражений: пол, бруски, небо. Воду и лёд в отражении не ищет – упрощение.
// Шершавый металл отражает не в одну сторону, а пучком (GGX: Walter и др., 2007): среднее по нескольким направлениям пучка плюс блик источника.
fn rough_(p: vec3f, d: vec3f, n: vec3f, a: f32) -> vec3f {
  let side = normalize(cross(n, select(vec3f(0, 1, 0), vec3f(1, 0, 0), abs(n.y) > 0.9))); let over = cross(n, side); var c = vec3f(0);
  for (var k = 0; k < RAYS_; k++) {
    let u = (f32(k) + 0.5) / f32(RAYS_); let wide = a * sqrt(u / (1 - u)); let turn = 2.39996 * f32(k); let h = normalize(n + wide * (side * cos(turn) + over * sin(turn)));
    let r = reflect(d, h); c += around_(p, select(r, r - 2 * dot(r, n) * n, dot(r, n) < 0)) / f32(RAYS_);
  }
  let s = toward(p); let slope = dot(n, s.xyz); if (slope <= 0) { return c; } let h = normalize(s.xyz - d); let q = dot(n, h) * dot(n, h) * (a * a - 1) + 1; let see = max(-dot(n, d), 0.01);
  return c + a * a / (PI * q * q) * 0.5 / mix(2 * slope * see, slope + see, a) * shone(eye.glow, eye.half / s.w, slope) * arrived(p + n * 4 * eye.wide / eye.rays);
}
const RAYS_ = 16;
// Что вокруг, без самого источника: его блик считается отдельно.
fn around_(p: vec3f, d: vec3f) -> vec3f { let s = stops(p, d); if (s.which == -2) { return air(d); } return solid(s.which, p + d * s.t, d, s.n); }
fn glance(p: vec3f, d: vec3f) -> vec3f { let s = stops(p, d); if (s.which == -2) { return sky(p, d, 1e9); } return solid(s.which, p + d * s.t, d, s.n) + sky(p, d, s.t); }
