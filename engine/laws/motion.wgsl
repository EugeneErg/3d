// Закон движения. Чистые функции: ни сетки, ни порядка обхода здесь нет.

fn fall(v: vec3f, g: vec3f, dt: f32) -> vec3f { return v + g * dt; }

// Где между центрами двух клеток проходит поверхность: там давление равно наружному.
fn surface(inside: f32, outside: f32) -> f32 {
  let a = inside - 0.5; let b = outside - 0.5;
  var t = 1f;
  if (a <= 0.02) { t = 0.5; } else if (b < 0) { t = a / (a - b); }
  return clamp(t, 0.35, 1f);
}

// Жидкость не сжимается: лишнее расходится, недостача внутри стягивается.
fn crowding(fullness: f32, inner: bool, size: f32, dt: f32) -> f32 {
  let c = fullness - 1;
  if (c > 0) { return min(c, 0.5) * size / dt * 0.12; }
  if (inner) { return max(c, -0.3) * size / dt * 0.05; }
  return 0f;
}
