// Рисунок вещества: зёрна разного цвета, у каждого своя середина (ячейки Вороного). Считается от места в самом теле, поэтому едет и вертится вместе с ним.
// Три ровных случайных числа из трёх целых (PCG3D: Jarzynski и Olano, 2020).
fn rolled(c: vec3i) -> vec3f {
  var v = bitcast<vec3u>(c) * 1664525u + 1013904223u; v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y; v ^= v >> vec3u(16u); v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y; return vec3f(v) / 4294967296f;
}
// Какую долю света отражает место x в теле. which – номер рисунка, foot – сколько метров тела накрывает точка экрана: крупнее зерна – видна середина.
fn grainOf(which: u32, plain: vec3f, x: vec3f, foot: f32) -> vec3f {
  if (which == 0) { return plain; } let g = eye.grains[which - 1u]; let small = min(g.size.x, min(g.size.y, g.size.z)); let seen_ = min(1f, small / max(foot, 1e-6)); if (seen_ < 0.05) { return plain; }
  let q = x / g.size.xyz; let b = vec3i(floor(q)); let f = q - vec3f(b); var near = 9f; var own = b;
  for (var k = 0; k < 27; k++) { let o = vec3i(k % 3, (k / 3) % 3, k / 9) - 1; let d = vec3f(o) + rolled(b + o) - f; let l = dot(d, d); if (l < near) { near = l; own = b + o; } }
  let luck = rolled(own + 7919); var pick = luck.x; var c = g.parts[0].rgb; for (var k = 0; k < 4; k++) { c = g.parts[k].rgb; pick -= g.parts[k].w; if (pick <= 0) { break; } }
  return mix(plain, c * (1 + g.size.w * (luck.y - 0.5)), seen_);
}
// Сколько метров накрывает точка экрана на таком расстоянии.
fn footOf(far: f32) -> f32 { return far * 2 * eye.lens / eye.screen.y; }
