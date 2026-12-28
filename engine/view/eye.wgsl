// Глаз, сцена и источник света – одно и то же для всех программ картинки.
struct Eye {
  at: vec3f, lens: f32,
  right: vec3f, aspect: f32,
  up: vec3f, radius: f32,
  ahead: vec3f, fine: f32, // во сколько раз поверхность по частицам мельче клеток, 0 – её нет
  screen: vec2f, solids: f32, boxes: f32, // сколько непрозрачных брусков (они первые) и сколько всего
  cells: vec3f, size: f32,
  eats: vec3f, metal: f32,     // сколько красного, зелёного и синего гасит метр налитого; металл ли оно
  tint: vec4f,                 // цвет поверхности металла или мутной толщи; w – преломление жидкого
  other: vec4f,                // цвет твёрдого из другого вещества; w – преломление твёрдого
  // Источник. Всё в долях расстояния до него, поэтому солнце за 150 млн км и лампа в полуметре считаются одной формулой.
  to: vec3f, near: f32,        // куда он от середины сцены; единица, делённая на расстояние, 1/м
  middle: vec3f, half: f32,    // середина сцены; синус половины его поперечника оттуда
  glow: vec3f, wide: f32,      // яркость поверхности; полразмера освещённого куска карты, м
  side: vec3f, tile: f32,      // оси карты света; плитка пола, м
  over: vec3f, rays: f32,      // сторона карты в лучах
  above: vec3f, floor: f32,    // свет солнца над воздухом; какую долю возвращает пол
  dome: vec3f, dark: f32,      // освещённость от неба; есть ли в налитом непрозрачное
  air: vec3f, low: f32,        // сколько рассеивает воздух; высота пола, м
  walls: vec3f, beat: f32,     // яркость стен комнаты, если мы не под небом; номер кадра
}
@group(0) @binding(0) var<uniform> eye: Eye;
const BEHIND = 48f; // на сколько полуклеток карты света надо быть глубже препятствия, чтобы считаться за ним: наклонная поверхность за шесть клеток уходит глубже себя самой
const NEAR = 0.05; const FAR = 30f;
// Точка мира -> x вправо, y вверх, z вперёд от глаза.
fn seen(p: vec3f) -> vec3f { let d = p - eye.at; return vec3f(dot(d, eye.right), dot(d, eye.up), dot(d, eye.ahead)); }
fn onScreen(s: vec3f) -> vec4f { return vec4f(s.x / (eye.lens * eye.aspect), s.y / eye.lens, (s.z - NEAR) * FAR / (FAR - NEAR), s.z); }
fn ray(uv: vec2f) -> vec3f { let q = vec2f(uv.x * 2 - 1, 1 - uv.y * 2); return eye.ahead + eye.right * q.x * eye.lens * eye.aspect + eye.up * q.y * eye.lens; }
fn sheet(i: u32) -> vec4f { return vec4f(f32(i & 1u) * 4 - 1, f32(i >> 1u) * 4 - 1, 0, 1); }
// Куда от точки до источника и во сколько раз он дальше, чем от середины.
fn toward(p: vec3f) -> vec4f { let v = eye.to + (eye.middle - p) * eye.near; let l = length(v); return vec4f(v / l, l); }
// Что видно там, где ничего нет: небо и сам источник. reach – докуда луч свободен, м.
fn sky(p: vec3f, d: vec3f, reach: f32) -> vec3f {
  let s = toward(p); var c = vec3f(0);
  if (reach > 1e8) { c = dome(eye.above, eye.air, d.y, eye.to.y, dot(d, eye.to)) + eye.walls; }
  if (reach * eye.near < s.w) { return c; }
  // Источник мельче точки экрана размазываем на точку: света столько же.
  let half = eye.half / s.w; let dot_ = 2 * eye.lens / eye.screen.y; let shown = max(half, dot_); let off = length(cross(d, s.xyz));
  if (dot(d, s.xyz) <= 0) { return c; }
  return c + eye.glow * pow(half / shown, 2f) * (1 - smoothstep(shown - 0.5 * dot_, shown + 0.5 * dot_, off));
}
// Плёнка глаза: свет, который пришёл, – в цвет экрана.
fn developed(light: vec3f) -> vec3f { let c = 1 - exp(-light); return select(1.055 * pow(c, vec3f(1 / 2.4)) - 0.055, 12.92 * c, c < vec3f(0.0031308)); }
