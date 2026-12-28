// Брызги: частицы, которые оторвались от воды. Те, что внутри, уже нарисованы поверхностью.
@group(0) @binding(1) var<storage, read> place: array<vec4f>;
@group(0) @binding(2) var skin: texture_3d<f32>;
@group(0) @binding(3) var soft: sampler;
fn level(x: vec3f) -> f32 { return textureSampleLevel(skin, soft, x / (eye.cells * eye.size), 0).x; }
struct Out { @builtin(position) at: vec4f, @location(0) q: vec2f, @location(1) z: f32, @location(2) @interpolate(flat) r: f32 }
@vertex fn vs(@builtin(vertex_index) i: u32, @builtin(instance_index) p: u32) -> Out {
  let q = array<vec2f, 6>(vec2f(-1,-1), vec2f(1,-1), vec2f(1,1), vec2f(-1,-1), vec2f(1,1), vec2f(-1,1))[i];
  let x = place[p].xyz; let h = eye.size; let l = level(x); var out = Out(vec4f(2, 2, 2, 1), q, 0, 0);
  if (l > 0.5 || x.y < -500) { return out; }
  let g = vec3f(level(x + vec3f(h, 0, 0)) - level(x - vec3f(h, 0, 0)), level(x + vec3f(0, h, 0)) - level(x - vec3f(0, h, 0)), level(x + vec3f(0, 0, h)) - level(x - vec3f(0, 0, h))) * 0.5;
  // Далеко ли до воды, в клетках.
  let far = (0.5 - l) / max(length(g), 0.001); let r = eye.radius * smoothstep(0.5, 1f, far);
  if (r <= 0) { return out; }
  let s = seen(x); return Out(onScreen(vec3f(s.xy + q * r, s.z)), q, s.z, r);
}
@group(0) @binding(4) var picture: texture_2d<f32>;
@group(0) @binding(5) var first: texture_2d<f32>;
struct Pix { @location(0) colour: vec4f, @builtin(frag_depth) deep: f32 }
// Капля – шар: отражает небо, а сквозь неё видно то, что за ней, сдвинутое её кривизной.
@fragment fn fs(o: Out) -> Pix {
  let r = dot(o.q, o.q); if (r > 1) { discard; }
  let up = sqrt(1 - r); let z = o.z - o.r * up; let near = textureLoad(first, vec2i(o.at.xy), 0).x; if (near > 0 && near < z) { discard; }
  let n = eye.right * o.q.x + eye.up * o.q.y - eye.ahead * up; let uv = o.at.xy / eye.screen; let d = normalize(ray(uv)); let x = eye.at + d * z;
  let f = select(thrown(max(-dot(n, d), 0f), 1f, eye.tint.w), 1f, eye.metal > 0); let far = 4 * o.r * (1 - 1 / eye.tint.w) / (2 * eye.lens * z);
  let back = textureSampleLevel(picture, soft, uv - vec2f(o.q.x / eye.aspect, -o.q.y) * far, 0).rgb; let c = mix(back, sky(x, reflect(d, n), 1e9) * select(vec3f(1), eye.tint.rgb, eye.metal > 0), f);
  return Pix(vec4f(developed(c), 1), (z - NEAR) * FAR / (FAR - NEAR) / z);
}
