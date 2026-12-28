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
// Освещённость площадки: источник, небо сверху, отсвет пола снизу.
fn light(p: vec3f, n: vec3f) -> vec3f {
  let s = toward(p); let straight = shone(eye.glow, eye.half / s.w, dot(n, s.xyz)); let around = 0.5 * n.y;
  return straight * arrived(p + n * 4 * eye.wide / eye.rays) + eye.dome * (0.5 + around) + eye.floor * (shone(eye.glow, eye.half / s.w, s.y) + eye.dome) * (0.5 - around);
}
fn ground(p: vec3f, d: vec3f) -> vec3f {
  // Линии плитки там, где точка экрана шире линии, сливаются в ровный цвет.
  let foot = length(p - eye.at) * 2 * eye.lens / eye.screen.y / max(abs(normalize(p - eye.at).y), 0.05); let q = abs(fract(p.xz / eye.tile + 0.5) - 0.5) * eye.tile;
  let thin = 0.012 * eye.tile; let line = max(1 - smoothstep(thin, thin + foot, q.x), 1 - smoothstep(thin, thin + foot, q.y)) * min(1f, 2 * thin / foot + 0.1);
  return light(p, vec3f(0, 1, 0)) * eye.floor * (1 - 0.35 * line) / PI;
}
fn solid(i: i32, p: vec3f, d: vec3f, n: vec3f) -> vec3f { if (i == -1) { return ground(p, d); } return bars[i].tint.rgb * light(p, n) / PI; }
// Короткий взгляд для отражений: пол, бруски, небо. Воду и лёд в отражении не ищет – упрощение.
fn glance(p: vec3f, d: vec3f) -> vec3f { let s = stops(p, d); if (s.which == -2) { return sky(p, d, 1e9); } return solid(s.which, p + d * s.t, d, s.n) + sky(p, d, s.t); }
