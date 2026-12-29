struct Eye { view: mat4x4f, sun: vec4f, tint: vec4f }
struct Pose { at: vec4f, turn: vec4f, tint: vec4f }
@group(0) @binding(0) var<uniform> eye: Eye; @group(0) @binding(1) var<storage, read> poses: array<Pose>;
struct Out { @builtin(position) spot: vec4f, @location(0) at: vec3f, @location(1) @interpolate(flat) who: u32, @location(2) own: vec3f }
fn spun(q: vec4f, v: vec3f) -> vec3f { let t = 2 * cross(q.xyz, v); return v + q.w * t + cross(q.xyz, t); }
@vertex fn body(@location(0) p: vec3f, @location(1) who: u32) -> Out { let q = poses[who]; let x = q.at.xyz + spun(q.turn, p); return Out(eye.view * vec4f(x, 1), x, who, p); }
// Тень на полу – то же тело, спроецированное вдоль солнца.
@vertex fn shade(@location(0) p: vec3f, @location(1) who: u32) -> Out { let q = poses[who]; let x = q.at.xyz + spun(q.turn, p); let y = x - eye.sun.xyz * (x.y / eye.sun.y); return Out(eye.view * vec4f(y.x, 0.0008, y.z, 1), y, who, p); }
@vertex fn ground(@builtin(vertex_index) i: u32) -> Out { let c = vec2f(f32(i & 1u), f32(i >> 1u)) * 8 - 4; return Out(eye.view * vec4f(c.x, 0, c.y, 1), vec3f(c.x, 0, c.y), 0u, vec3f(0)); }
fn noise(p: vec3f) -> f32 { let c = floor(p); let h = dot(c, vec3f(127.1, 311.7, 74.7)); return fract(sin(h) * 43758.5453); }
@fragment fn solid(o: Out) -> @location(0) vec4f {
  let n = normalize(cross(dpdy(o.at), dpdx(o.at))); let t = poses[o.who].tint; let lit = max(dot(n, eye.sun.xyz), 0f); let sky = 0.35 + 0.2 * n.y; var c = t.rgb * (sky + 0.75 * lit);
  if (t.w > 0.5 && t.w < 1.5) { let g = noise(o.own * 160); c *= select(1.05, 0.35, g < 0.14) - 0.12 * step(0.8, g); } return vec4f(pow(c, vec3f(1 / 2.2)), 1);
}
@fragment fn dark() -> @location(0) vec4f { return vec4f(0.02, 0.03, 0.05, 1); }
@fragment fn floor_(o: Out) -> @location(0) vec4f { let g = abs(fract(o.at.xz * 5) - 0.5); let w = fwidth(o.at.xz * 5); let line = 1 - min(min((0.5 - g.x) / w.x, (0.5 - g.y) / w.y), 1f); let far = saturate(length(o.at.xz) / 3.6); return vec4f(mix(vec3f(0.62, 0.64, 0.65) - 0.1 * line, vec3f(0.80, 0.83, 0.85), far * far), 1); }
