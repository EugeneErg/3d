// Закон движения. Чистые функции: ни сетки, ни порядка обхода здесь нет.

// Куда и как сильно тянет в этой точке. Единственное место, где живёт тяжесть: «низа» у мира нет.
fn pull(x: vec3f) -> vec3f {
  var g = world.gravity;
  for (var k = 0; k < 4; k++) {
    let d = world.pulls[k].xyz - x;
    g += world.pulls[k].w * d / pow(dot(d, d) + 0.0025, 1.5);
  }
  return g;
}

// Где между центрами двух клеток проходит поверхность: там давление равно наружному.
fn surface(inside: f32, outside: f32) -> f32 {
  let a = inside - 0.5; let b = outside - 0.5;
  var t = 1f;
  if (a <= 0.02) { t = 0.5; } else if (b < 0) { t = a / (a - b); }
  // Ближе трети клетки не верим: иначе тонкие брызги получают десятикратный толчок и волна взрывается.
  return clamp(t, 0.35, 1f);
}

// Жидкость не сжимается: какую долю клетки надо освободить (плюс) или занять (минус).
// У поверхности клетка полна не до краёв, и это не пустота.
fn crowding(fullness: f32, inner: bool) -> f32 {
  let c = clamp(fullness - 1, -0.3, 4) * 0.25;
  return select(max(c, 0f), c, inner);
}

// То же как высота: работа против тяжести. Берём разность высот между клетками, а не саму силу:
// тогда сумма по любому кругу ровно ноль, и тяжесть не может раскрутить жидкость сама собой.
fn height(x: vec3f) -> f32 {
  var h = -dot(world.gravity, x);
  for (var k = 0; k < 4; k++) { let d = world.pulls[k].xyz - x; h -= world.pulls[k].w / sqrt(dot(d, d) + 0.0025); }
  return h;
}

// Мелкие пузыри в жидкости (меньше клетки) идут против тяжести. Davies и Taylor, поперечник 1 см. Без тяжести стоят.
fn rise(g: vec3f) -> vec3f { let a = length(g); return -g / max(a, 0.000001) * 0.707 * sqrt(a * 0.01); }
// Пузырь поперечником d (Clift, Grace, Weber, 1978). Без тяжести стоит на месте.
fn ascent(g: f32, d: f32) -> f32 {
  if (g < 0.001) { return 0f; }
  let free = sqrt(2.14 * world.tension / (world.density * d) + 0.505 * g * d);
  return min(free, g * d * d / 0.00001); // совсем мелкий всплывает медленно, по Стоксу
}
