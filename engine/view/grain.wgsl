// Рисунок вещества: зёрна разного цвета, у каждого своя середина (ячейки Вороного). Считается от места в самом теле, поэтому едет и вертится вместе с ним.
// Три ровных случайных числа из трёх целых (PCG3D: Jarzynski и Olano, 2020).
fn rolled(c: vec3i) -> vec3f {
  var v = bitcast<vec3u>(c) * 1664525u + 1013904223u; v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y; v ^= v >> vec3u(16u); v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y; return vec3f(v) / 4294967296f;
}
// К какому зерну относится место q (в долях зерна): его номер и где от места его середина.
struct Own { which: vec3i, to: vec3f }
fn ownGrain(q: vec3f) -> Own {
  let b = vec3i(floor(q)); let f = q - vec3f(b); var near = 9f; var own = Own(b, vec3f(0));
  for (var k = 0; k < 27; k++) { let o = vec3i(k % 3, (k / 3) % 3, k / 9) - 1; let d = vec3f(o) + rolled(b + o) - f; let l = dot(d, d); if (l < near) { near = l; own = Own(b + o, d); } }
  return own;
}
// Какая доля рисунка видна: зерно мельче точки экрана сливается с соседями.
fn sharp(size: vec3f, foot: f32) -> f32 { return min(1f, min(size.x, min(size.y, size.z)) / max(foot, 1e-6)); }
// Поверхность из отдельных зёрен: каждое круглое и смотрит от своей середины.
const ROUND = 0.8; // насколько зерно выступает из соседних, долей его самого
fn bumpy(which: u32, n: vec3f, x: vec3f, foot: f32) -> vec3f {
  if (which == 0) { return n; } let size = eye.grains[which - 1u].size.xyz; let seen_ = sharp(size, foot); if (seen_ < 0.05) { return n; } let side = -ownGrain(x / size).to; return normalize(n + (side - n * dot(side, n)) * ROUND * seen_);
}
// Какую долю света отражает место x в теле. which – номер рисунка, foot – сколько метров тела накрывает точка экрана: крупнее зерна – видна середина.
fn grainOf(which: u32, plain: vec3f, x: vec3f, foot: f32) -> vec3f {
  if (which == 0) { return plain; } let g = eye.grains[which - 1u]; let seen_ = sharp(g.size.xyz, foot); if (seen_ < 0.05) { return plain; }
  let luck = rolled(ownGrain(x / g.size.xyz).which + 7919); var pick = luck.x; var c = g.parts[0].rgb; for (var k = 0; k < 4; k++) { c = g.parts[k].rgb; pick -= g.parts[k].w; if (pick <= 0) { break; } }
  return mix(plain, c * (1 + g.size.w * (luck.y - 0.5)), seen_);
}
// Сколько метров накрывает точка экрана на таком расстоянии.
fn footOf(far: f32) -> f32 { return far * 2 * eye.lens / eye.screen.y; }
