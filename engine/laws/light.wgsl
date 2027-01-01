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
// Воздух на луче: солнечный свет, рассеянный к нам один раз, и тот, что уже ходил по небу, – со всех сторон поровну (around – освещённость от неба).
// thick – сколько рассеивает весь воздух по отвесу, path – во сколько раз больше его на этом луче.
fn haze_(sent: vec3f, around: vec3f, thick: vec3f, path: f32, high: f32, turn: f32) -> vec3f {
  let phase = 0.75 * (1 + turn * turn) / (4 * PI);
  return (sent * phase * exp(-thick * 0.5 / max(high, 0.02)) + around / (2 * PI)) * (1 - exp(-thick * path));
}
// Небо. Ниже горизонта – земля, видная с высоты сквозь тот же воздух: чем дальше, тем голубее. rise – какая доля воздуха под нами, soil – сколько света она отражает.
fn dome(sent: vec3f, around: vec3f, thick: vec3f, up: f32, high: f32, turn: f32, rise: f32, soil: vec3f) -> vec3f {
  if (up >= 0) { return haze_(sent, around, thick, 1 / max(up, 0.02), high, turn); }
  let path = rise / max(-up, 0.02); return haze_(sent, around, thick, path, high, turn) + soil / PI * (sent * high * exp(-thick / max(high, 0.02)) + around) * exp(-thick * path);
}
// Капля тумана шлёт свет больше вперёд (Хеньи и Гринстейн, 1941).
fn forward(turn: f32, g: f32) -> f32 { let q = 1 + g * g - 2 * g * turn; return (1 - g * g) / (4 * PI * q * sqrt(q)); }

// Мутный слой: гасит (a) и рассеивает (s), оба – на всю толщу слоя. Кубелка и Мунк, 1931; из рассеяния в одну сторону уходит 3/4, а гашение рассеянного вдвое больше прямого (Ишимару, 1978; по памяти).
// Сколько рассеянного света пройдёт насквозь.
fn seeps(a: vec3f, s: vec3f) -> vec3f { let back = max(0.75 * s, vec3f(1e-3)); let k = 1 + 2 * a / back; let b = sqrt(k * k - 1); let q = min(b * back, vec3f(40)); return select(1 / (1 + back), b / (k * sinh(q) + b * cosh(q)), q > vec3f(1e-3)); }
// Какого цвета толща без дна.
fn bleached(a: vec3f, s: vec3f) -> vec3f { let k = 2 * a / max(0.75 * s, vec3f(1e-6)); return 1 + k - sqrt(k * k + 2 * k); }
