@group(0) @binding(1) var<storage, read> place: array<vec4f>;
@group(0) @binding(2) var<storage, read> skin: array<vec2f>;
fn at(c: vec3f) -> vec2f { let q = clamp(c, vec3f(0), eye.cells - 1); return skin[u32(q.x + eye.cells.x * (q.y + eye.cells.y * q.z))]; }
// Наполненность и куда она растёт.
fn fullness(x: vec3f) -> vec4f {
  let g = x / eye.size - 0.5; let b = floor(g); let f = g - b; var out = vec4f(0);
  for (var k = 0u; k < 8u; k++) {
    let o = vec3f(vec3u(k & 1u, (k >> 1u) & 1u, k >> 2u)); let v = at(b + o).x; let w = mix(1 - f, f, o); let s = o * 2 - 1;
    out += v * vec4f(s.x * w.y * w.z, s.y * w.x * w.z, s.z * w.x * w.y, w.x * w.y * w.z);
  }
  return out;
}
// Шарик у поверхности ставим так, чтобы он касался её изнутри. Брызги и глубина не трогаются.
fn settled(x: vec3f) -> vec3f {
  let f = fullness(x); let steep = length(f.xyz);
  if (f.w < 0.2 || steep < 0.12) { return x; }
  let deep = (f.w - 0.5) / steep * eye.size;
  if (deep > eye.radius * 1.5) { return x; }
  let pull = clamp(eye.radius - deep, -eye.size * 0.7, eye.size * 0.7);
  return x + f.xyz / steep * pull * smoothstep(0.2, 0.35, f.w);
}
struct Out { @builtin(position) at: vec4f, @location(0) q: vec2f, @location(1) z: f32, @location(2) froth: f32 }
@vertex fn vs(@builtin(vertex_index) i: u32, @builtin(instance_index) p: u32) -> Out {
  let q = array<vec2f, 6>(vec2f(-1,-1), vec2f(1,-1), vec2f(1,1), vec2f(-1,-1), vec2f(1,1), vec2f(-1,1))[i];
  var s = seen(settled(place[p].xyz)); s = vec3f(s.xy + q * eye.radius, s.z);
  return Out(onScreen(s), q, s.z, min(at(floor(place[p].xyz / eye.size)).y, 1f));
}
struct Pix { @location(0) z: f32, @builtin(frag_depth) deep: f32 }
@fragment fn front(o: Out) -> Pix {
  let r = dot(o.q, o.q); if (r > 1) { discard; }
  let z = o.z - eye.radius * sqrt(1 - r);
  return Pix(z, (z - NEAR) * FAR / (FAR - NEAR) / z);
}
@fragment fn thick(o: Out) -> @location(0) vec2f {
  let r = dot(o.q, o.q); if (r > 1) { discard; }
  return eye.radius * 0.9 * (1 - r) * vec2f(1, o.froth);
}
