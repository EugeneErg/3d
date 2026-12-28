@group(0) @binding(1) var deep: texture_2d<f32>;
@group(0) @binding(2) var thickness: texture_2d<f32>;
@group(0) @binding(3) var scene: texture_2d<f32>;
@group(0) @binding(4) var sceneZ: texture_2d<f32>;
@group(0) @binding(5) var soft: sampler;
@group(0) @binding(6) var facing: texture_2d<f32>; // куда смотрит жидкость и как она далеко, 0 – её нет
@group(0) @binding(7) var firm: texture_2d<f32>;   // то же у твёрдого
@group(0) @binding(8) var stuff: texture_2d<f32>;  // твёрдого на пути луча, м; муть на нём; доля другого вещества
@vertex fn vs(@builtin(vertex_index) i: u32) -> @builtin(position) vec4f { return sheet(i); }

fn behind(uv: vec2f) -> vec3f {
  let c = textureSampleLevel(scene, soft, uv, 0);
  return mix(sky(normalize(ray(uv))), c.rgb, c.a);
}
const LAMP = vec3f(-0.35, 0.85, 0.40);
// На сколько уедет фон за преломившим куском. Сдвиг в метрах, поэтому вблизи и издали вещество одно и то же.
fn shifted(uv: vec2f, n: vec3f, thick: f32, z: f32, bends: f32) -> vec2f {
  let far = min(thick, 0.4) * (1 - 1 / bends) / (2 * eye.lens * z); return uv - vec2f(dot(n, eye.right) / eye.aspect, -dot(n, eye.up)) * far;
}
fn mirror(d: vec3f, n: vec3f) -> f32 { return 0.02 + 0.98 * pow(1 - max(-dot(d, n), 0f), 5f); }
fn shines(d: vec3f, n: vec3f) -> f32 { return pow(max(dot(reflect(d, n), normalize(LAMP)), 0f), 300f) * 1.5; }
// Цвет твёрдого в точке экрана.
fn hard(uv: vec2f) -> vec3f {
  let c = vec2i(uv * eye.screen); let f = textureLoad(firm, c, 0); let s = textureLoad(stuff, c, 0); let d = normalize(ray(uv));
  var n = normalize(f.xyz); if (dot(n, d) > 0) { n = -n; }
  let light = (0.62 + 0.42 * max(dot(n, normalize(LAMP)), 0f)) * mix(1f, 0.6, eye.dusk);
  if (s.z > 0.5 || eye.metal > 0) { return select(eye.tint.rgb, eye.other.rgb, s.z > 0.5) * (0.75 * light + 0.25 * sky(reflect(d, n))); }
  // Прозрачное: фон сквозь него сдвинут, гнёзда пузырьков белые, толща голубеет.
  let back = behind(shifted(uv, n, s.x, f.w, 1.31)) * exp(-vec3f(9, 2.2, 1) * s.x);
  let body = mix(back, eye.tint.rgb * 1.06 * light, 1 - exp(-s.y));
  return mix(body, sky(reflect(d, n)), mirror(d, n)) + shines(d, n);
}
@fragment fn fs(@builtin(position) at: vec4f) -> @location(0) vec4f {
  let c = vec2i(at.xy); let uv = at.xy / eye.screen; let first = textureLoad(deep, c, 0).x; let wall = textureLoad(sceneZ, c, 0).x;
  if (first <= 0 || (wall > 0 && wall < first)) { return vec4f(behind(uv), 1); }
  let f = textureLoad(facing, c, 0); let solid = textureLoad(firm, c, 0).w; let z = f.w;
  if (z <= 0 || (solid > 0 && solid <= z)) { return vec4f(hard(uv), 1); }
  let d = normalize(ray(uv)); var n = normalize(f.xyz); if (dot(n, d) > 0) { n = -n; }
  if (eye.metal > 0) { return vec4f(eye.tint.rgb * sky(reflect(d, n)), 1); }
  // Преломление: чем толще жидкость и круче поверхность, тем сильнее сдвигается фон.
  let thick = textureLoad(thickness, c, 0).x; var through = shifted(uv, n, thick, z, 1.33);
  let hit = textureLoad(sceneZ, vec2i(through * eye.screen), 0).x; if (hit > 0 && hit < z) { through = uv; }
  var under = behind(through); if (textureLoad(firm, vec2i(through * eye.screen), 0).w > z) { under = hard(through); }
  let clear = exp(-eye.dims * thick); let inside = under * clear + vec3f(0.03, 0.23, 0.31) * (1 - clear);
  return vec4f(mix(inside, sky(reflect(d, n)), mirror(d, n)) + shines(d, n), 1);
}
