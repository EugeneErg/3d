struct Grains { size: vec4f, parts: array<vec4f, 4> } // размер зерна, м; w – насколько зёрна разной светлоты. У части w – её доля
// Глаз, сцена и источник света – одно и то же для всех программ картинки.
struct Eye {
  at: vec3f, lens: f32,
  right: vec3f, aspect: f32,
  up: vec3f, solids: f32,      // сколько непрозрачных брусков, они в списке первые
  ahead: vec3f, boxes: f32,    // сколько брусков всего
  screen: vec2f, rise: f32, foggy: f32, // какая доля воздуха ниже нас; бывает ли здесь туман
  cells: vec3f, size: f32,
  eats: vec3f, metal: f32,     // сколько красного, зелёного и синего гасит метр налитого; металл ли оно
  tint: vec4f,                 // цвет поверхности металла или мутной толщи; w – преломление жидкого
  waves: vec3f, wide_: f32,    // постоянная Планка на длину каждой из трёх волн, К; полразмера площадки, м
  soil: vec3f, blank_: f32,    // какую долю света отражает далёкая земля
  burn: vec3f, brews: f32,    // brews – разные ли в сцене жидкости; чем умножить закон Планка, чтобы раскалённое светилось наравне с источником
  kinds: array<vec4f, 8>,      // по номеру вещества: какую долю света отражает; w: 0 – прозрачное, 1 – непрозрачное, 2 и больше – металл, сверх двух – насколько он шершав
  clears: array<vec4f, 8>,     // оно же, когда прозрачное и твёрдое: сколько красного, зелёного и синего гасит метр; w – преломление
  mists: array<vec4f, 2>,      // и сколько света рассеивает метр, по четыре вещества в строке
  drawn: array<vec4f, 2>,      // и какой у него рисунок, считая с единицы; ноль – одноцветное
  grains: array<Grains, 8>,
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
const BEAM = 1024f; // дробность света в накопителе карты: пишет photons, читает settle
const BEHIND = 48f; // на сколько полуклеток карты света надо быть глубже препятствия, чтобы считаться за ним: наклонная поверхность за шесть клеток уходит глубже себя самой
fn ray(uv: vec2f) -> vec3f { let q = vec2f(uv.x * 2 - 1, 1 - uv.y * 2); return eye.ahead + eye.right * q.x * eye.lens * eye.aspect + eye.up * q.y * eye.lens; }
fn sheet(i: u32) -> vec4f { return vec4f(f32(i & 1u) * 4 - 1, f32(i >> 1u) * 4 - 1, 0, 1); }
// Куда от точки до источника и во сколько раз он дальше, чем от середины.
fn toward(p: vec3f) -> vec4f { let v = eye.to + (eye.middle - p) * eye.near; let l = length(v); return vec4f(v / l, l); }
// Небо и далёкая земля или стены комнаты.
fn air(d: vec3f) -> vec3f { if (eye.above.g > 0) { return dome(eye.above, eye.dome, eye.air, d.y, eye.to.y, dot(d, eye.to), eye.rise, eye.soil); } return eye.walls; }
// Что видно там, где ничего нет: небо и сам источник. reach – докуда луч свободен, м.
fn sky(p: vec3f, d: vec3f, reach: f32) -> vec3f {
  let s = toward(p); var c = vec3f(0);
  if (reach > 1e8) { c = air(d); }
  if (reach * eye.near < s.w) { return c; }
  // Источник мельче точки экрана размазываем на точку: света столько же.
  let half = eye.half / s.w; let dot_ = 2 * eye.lens / eye.screen.y; let shown = max(half, dot_); let off = length(cross(d, s.xyz));
  if (dot(d, s.xyz) <= 0) { return c; }
  return c + eye.glow * pow(half / shown, 2f) * (1 - smoothstep(shown - 0.5 * dot_, shown + 0.5 * dot_, off));
}
// Свет, который пришёл, – в цвет экрана: тени гуще, а яркое не обрывается, а бледнеет. Так ложится на киноплёнку (кривая ACES, приближение Narkowicz, 2015).
fn developed(light: vec3f) -> vec3f { let c = clamp(light * (2.51 * light + 0.03) / (light * (2.43 * light + 0.59) + 0.14), vec3f(0), vec3f(1)); return select(1.055 * pow(c, vec3f(1 / 2.4)) - 0.055, 12.92 * c, c < vec3f(0.0031308)); }
