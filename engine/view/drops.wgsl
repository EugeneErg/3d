// Брызги: частицы, которые оторвались от воды. Те, что внутри, уже нарисованы поверхностью.
@group(0) @binding(1) var<storage, read> place: array<vec4f>;
@group(0) @binding(2) var skin: texture_3d<f32>;
@group(0) @binding(3) var soft: sampler;
fn level(x: vec3f) -> f32 { return textureSampleLevel(skin, soft, x / (eye.cells * eye.size), 0).x; }
struct Out { @builtin(position) at: vec4f, @location(0) q: vec2f, @location(1) z: f32, @location(2) @interpolate(flat) r: f32, @location(3) @interpolate(flat) f: f32 }
@vertex fn vs(@builtin(vertex_index) i: u32, @builtin(instance_index) p: u32) -> Out {
  let q = array<vec2f, 6>(vec2f(-1,-1), vec2f(1,-1), vec2f(1,1), vec2f(-1,-1), vec2f(1,1), vec2f(-1,1))[i];
  let x = place[p].xyz; let h = eye.size; let l = level(x); var out = Out(vec4f(2, 2, 2, 1), q, 0, 0, 0);
  if (l > 0.5 || x.y < -500) { return out; }
  let g = vec3f(level(x + vec3f(h, 0, 0)) - level(x - vec3f(h, 0, 0)), level(x + vec3f(0, h, 0)) - level(x - vec3f(0, h, 0)), level(x + vec3f(0, 0, h)) - level(x - vec3f(0, 0, h))) * 0.5;
  // Далеко ли до воды, в клетках.
  let far = (0.5 - l) / max(length(g), 0.001); let r = eye.radius * smoothstep(0.5, 1f, far);
  if (r <= 0) { return out; }
  // Твёрдое брызгами не летает: у куска поверхность сглажена, и частицы его рёбер оказываются снаружи. Они уже нарисованы.
  let firm = textureSampleLevel(skin, soft, x / (eye.cells * eye.size), 0).z;
  if (firm > 0) { for (var k = 0; k < 27; k++) { if (level(x + h * (vec3f(vec3i(k % 3, (k / 3) % 3, k / 9)) - 1)) > 0.5) { return out; } } }
  let s = seen(x); return Out(onScreen(vec3f(s.xy + q * r, s.z)), q, s.z, r, firm);
}
struct Pix { @location(0) z: f32, @location(1) n: vec4f, @location(2) thick: f32, @builtin(frag_depth) deep: f32 }
@fragment fn fs(o: Out) -> Pix {
  let r = dot(o.q, o.q); if (r > 1) { discard; }
  let up = sqrt(1 - r); let z = o.z - o.r * up;
  return Pix(z, vec4f(eye.right * o.q.x + eye.up * o.q.y - eye.ahead * up, select(o.f * 2 * o.r * up, o.f, eye.metal > 0)), 2 * o.r * up, (z - NEAR) * FAR / (FAR - NEAR) / z);
}
