// Свет на границе двух прозрачных веществ. Одинаков для луча из глаза и луча от источника.
const PI = 3.14159;
// Какая доля отразится (Френель, без поляризации). from и to – преломление, slope – косинус угла падения. Единица – отразится весь.
fn thrown(slope: f32, from_: f32, to_: f32) -> f32 {
  let s = from_ / to_ * sqrt(max(0f, 1 - slope * slope)); if (s >= 1) { return 1f; }
  let t = sqrt(1 - s * s); let x = (from_ * slope - to_ * t) / (from_ * slope + to_ * t); let y = (from_ * t - to_ * slope) / (from_ * t + to_ * slope);
  return 0.5 * (x * x + y * y);
}
// Лист стекла – две поверхности, свет прыгает между ними.
fn sheetThrows(slope: f32, bends: f32) -> f32 { let f = thrown(slope, 1f, bends); return 2 * f / (1 + f); }
// Освещённость от светящегося шара: яркость на телесный угол. half – синус половины его видимого поперечника.
fn shone(glow: vec3f, half: f32, slope: f32) -> vec3f { return PI * glow * half * half * max(slope, 0f); }
// Небо: свет, рассеянный столбом воздуха один раз. thick – сколько рассеивает весь воздух по отвесу.
fn dome(sent: vec3f, thick: vec3f, up: f32, high: f32, turn: f32) -> vec3f {
  let phase = 0.75 * (1 + turn * turn) / (4 * PI);
  return sent * phase * (1 - exp(-thick / max(up, 0.02))) * exp(-thick * 0.5 / max(high, 0.02));
}
// Капля тумана шлёт свет больше вперёд (Хеньи и Гринстейн, 1941).
fn forward(turn: f32, g: f32) -> f32 { let q = 1 + g * g - 2 * g * turn; return (1 - g * g) / (4 * PI * q * sqrt(q)); }
