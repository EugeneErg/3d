struct Eye {
  at: vec3f, lens: f32,
  right: vec3f, aspect: f32,
  up: vec3f, radius: f32,
  ahead: vec3f, dusk: f32,
  screen: vec2f, fine: f32, blank: f32, // fine – во сколько раз поверхность по частицам мельче клеток, 0 – её нет
  cells: vec3f, size: f32,
  dims: vec3f, metal: f32, // сколько красного, зелёного и синего гасит метр; металл ли
  tint: vec4f,             // цвет поверхности металла или мутной толщи
  other: vec4f,            // цвет твёрдого из другого вещества
}
@group(0) @binding(0) var<uniform> eye: Eye;
const NEAR = 0.05; const FAR = 30f;
// Точка мира -> x вправо, y вверх, z вперёд от глаза.
fn seen(p: vec3f) -> vec3f { let d = p - eye.at; return vec3f(dot(d, eye.right), dot(d, eye.up), dot(d, eye.ahead)); }
fn onScreen(s: vec3f) -> vec4f {
  return vec4f(s.x / (eye.lens * eye.aspect), s.y / eye.lens, (s.z - NEAR) * FAR / (FAR - NEAR), s.z);
}
fn ray(uv: vec2f) -> vec3f {
  let q = vec2f(uv.x * 2 - 1, 1 - uv.y * 2);
  return eye.ahead + eye.right * q.x * eye.lens * eye.aspect + eye.up * q.y * eye.lens;
}
fn sheet(i: u32) -> vec4f { return vec4f(f32(i & 1u) * 4 - 1, f32(i >> 1u) * 4 - 1, 0, 1); }
fn sky(d: vec3f) -> vec3f {
  let h = clamp(d.y * 0.5 + 0.5, 0f, 1f);
  let up = mix(vec3f(0.86, 0.91, 0.94), vec3f(0.30, 0.50, 0.70), smoothstep(0.5, 0.95, h));
  let base = mix(vec3f(0.88, 0.90, 0.91), up, smoothstep(0.44, 0.54, h));
  let lamp = smoothstep(0.86, 0.93, dot(d, normalize(vec3f(-0.35, 0.85, 0.40))));
  // Вечером фон тёмный, а лампа та же.
  return base * mix(vec3f(1), vec3f(0.13, 0.16, 0.20), eye.dusk) + lamp * 0.9;
}
