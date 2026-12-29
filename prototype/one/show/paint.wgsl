struct Eye { view: mat4x4f, sun: vec4f }
@group(0) @binding(0) var<uniform> eye: Eye;
struct Out { @builtin(position) spot: vec4f, @location(0) at: vec3f, @location(1) tint: vec4f }
@vertex fn body(@location(0) p: vec3f, @location(1) tint: vec4f) -> Out { return Out(eye.view * vec4f(p, 1), p, tint); }
// Тень на полу – то же тело, спроецированное вдоль солнца.
@vertex fn shade(@location(0) p: vec3f, @location(1) tint: vec4f) -> Out { let q = p - eye.sun.xyz * (p.y / eye.sun.y); return Out(eye.view * vec4f(q.x, 0.001, q.z, 1), q, tint); }
@vertex fn ground(@builtin(vertex_index) i: u32) -> Out { let c = vec2f(f32(i & 1u), f32(i >> 1u)) * 16 - 8; return Out(eye.view * vec4f(c.x, 0, c.y, 1), vec3f(c.x, 0, c.y), vec4f(0)); }
@fragment fn solid(o: Out) -> @location(0) vec4f { let n = normalize(cross(dpdy(o.at), dpdx(o.at))); let c = o.tint.rgb * (0.35 + 0.2 * n.y + 0.75 * max(dot(n, eye.sun.xyz), 0f)); return vec4f(pow(c, vec3f(1 / 2.2)), 1); }
@fragment fn dark() -> @location(0) vec4f { return vec4f(0.02, 0.03, 0.05, 1); }
@fragment fn plane(o: Out) -> @location(0) vec4f { let g = abs(fract(o.at.xz * 5) - 0.5); let w = fwidth(o.at.xz * 5); let line = 1 - min(min((0.5 - g.x) / w.x, (0.5 - g.y) / w.y), 1f); let far = saturate(length(o.at.xz) / 6); return vec4f(mix(vec3f(0.62, 0.64, 0.65) - 0.1 * line, vec3f(0.80, 0.83, 0.85), far * far), 1); }
