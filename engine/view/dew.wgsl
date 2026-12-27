// Роса на стенках и под крышкой: по капле на клетку, размер – сколько набралось.
@group(0) @binding(1) var<storage, read> room: array<vec4f>;
struct Out { @builtin(position) at: vec4f, @location(0) q: vec2f }
@vertex fn vs(@builtin(vertex_index) i: u32, @builtin(instance_index) n: u32) -> Out {
  let q = array<vec2f, 6>(vec2f(-1,-1), vec2f(1,-1), vec2f(1,1), vec2f(-1,-1), vec2f(1,1), vec2f(-1,1))[i];
  let m = vec3u(eye.cells); let c = vec3u(n % m.x, (n / m.x) % m.y, n / (m.x * m.y));
  let dew = max(-room[c.x + (m.x + 1u) * (c.y + (m.y + 1u) * c.z)].z, 0f);
  if (dew < 0.0005) { return Out(vec4f(0, 0, 2, 1), q); }
  let r = eye.size * 0.5 * pow(dew * 0.2387, 0.33333) * 1.6;
  let h = fract(sin(vec3f(f32(n), f32(n) + 7, f32(n) + 13) * 12.9898) * 43758.5453);
  var x = (vec3f(c) + 0.2 + 0.6 * h) * eye.size; let top = eye.cells * eye.size;
  if (c.y + 2u == m.y) { x.y = (f32(c.y) + 1) * eye.size - r * 0.6; }
  else { if (c.x == 0u) { x.x = 0; } if (c.x + 1u == m.x) { x.x = top.x; } if (c.z == 0u) { x.z = 0; } if (c.z + 1u == m.z) { x.z = top.z; } }
  let s = seen(x);
  return Out(onScreen(vec3f(s.xy + q * r, s.z)), q);
}
@fragment fn fs(o: Out) -> @location(0) vec4f {
  let d = dot(o.q, o.q); if (d > 1) { discard; }
  let glare = smoothstep(0.4, 0f, distance(o.q, vec2f(-0.3, 0.4)));
  let c = mix(vec3f(0.78, 0.90, 0.95), vec3f(0.25, 0.48, 0.60), d * d * (0.7 - 0.3 * o.q.y)) + glare * 0.4;
  return vec4f(c, clamp(0.35 + 0.5 * d + 0.5 * glare, 0f, 0.95) * smoothstep(1f, 0.85, d));
}
