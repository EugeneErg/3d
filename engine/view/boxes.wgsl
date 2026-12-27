struct Out { @builtin(position) at: vec4f, @location(0) n: vec3f, @location(1) z: f32, @location(2) p: vec3f, @location(3) @interpolate(flat) kind: u32 }
@vertex fn vs(@builtin(vertex_index) i: u32, @location(0) lo: vec4f, @location(1) hi: vec4f) -> Out {
  let face = i / 6u; let axis = face / 2u; let side = f32(face & 1u);
  let q = array<vec2f, 6>(vec2f(0,0), vec2f(1,0), vec2f(1,1), vec2f(0,0), vec2f(1,1), vec2f(0,1))[i % 6u];
  var u = vec3f(0); u[axis] = side; u[(axis + 1u) % 3u] = q.x; u[(axis + 2u) % 3u] = q.y;
  var n = vec3f(0); n[axis] = side * 2 - 1;
  let p = mix(lo.xyz, hi.xyz, u); let s = seen(p);
  return Out(select(onScreen(s), vec4f(0, 0, 2, 1), lo.w == 3), n, s.z, p, u32(lo.w));
}
struct Pix { @location(0) colour: vec4f, @location(1) z: f32 }
@fragment fn fs(o: Out) -> Pix {
  let light = 0.55 + 0.45 * max(dot(o.n, normalize(vec3f(0.4, 0.8, 0.5))), 0f);
  var c = vec3f(0.62, 0.66, 0.70);
  let w = fwidth(o.p.xz * 4);
  if (o.kind == 0u) { c = vec3f(0.90, 0.60, 0.36); }
  if (o.kind == 1u) { c = vec3f(0.52, 0.68, 0.66); }
  if (o.kind == 4u) { c = vec3f(0.80, 0.81, 0.83); }
  if (o.kind == 2u) {
    let t = abs(fract(o.p.xz * 4) - 0.5);
    let line = 1 - min(smoothstep(0f, w.x + 0.012, 0.5 - t.x), smoothstep(0f, w.y + 0.012, 0.5 - t.y));
    c = mix(vec3f(0.93, 0.94, 0.94), vec3f(0.72, 0.76, 0.78), line) * mix(vec3f(1), vec3f(0.16, 0.18, 0.21), eye.dusk);
    return Pix(vec4f(c, 1 - smoothstep(1.6, 3.9, length(o.p.xz - vec2f(0.9, 0.4)))), o.z);
  }
  return Pix(vec4f(c * light * mix(1f, 0.6, eye.dusk), 1), o.z);
}
