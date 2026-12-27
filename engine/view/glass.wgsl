// Стекло: само почти не видно, видно отражение. Доля отражённого – из преломления (Френель).
@group(0) @binding(1) var sceneZ: texture_2d<f32>;
@group(0) @binding(2) var deep: texture_2d<f32>;
struct Out { @builtin(position) at: vec4f, @location(0) n: vec3f, @location(1) z: f32, @location(2) p: vec3f, @location(3) @interpolate(flat) bends: f32 }
@vertex fn vs(@builtin(vertex_index) i: u32, @location(0) lo: vec4f, @location(1) hi: vec4f) -> Out {
  let face = i / 6u; let axis = face / 2u; let side = f32(face & 1u);
  let q = array<vec2f, 6>(vec2f(0,0), vec2f(1,0), vec2f(1,1), vec2f(0,0), vec2f(1,1), vec2f(0,1))[i % 6u];
  var u = vec3f(0); u[axis] = side; u[(axis + 1u) % 3u] = q.x; u[(axis + 2u) % 3u] = q.y;
  var n = vec3f(0); n[axis] = side * 2 - 1;
  let p = mix(lo.xyz, hi.xyz, u); let s = seen(p);
  return Out(select(vec4f(0, 0, 2, 1), onScreen(s), lo.w == 3), n, s.z, p, hi.w);
}
@fragment fn fs(o: Out) -> @location(0) vec4f {
  let d = normalize(o.p - eye.at); let c = vec2i(o.at.xy);
  let wall = textureLoad(sceneZ, c, 0).x; let skin = textureLoad(deep, c, 0).x;
  if (dot(d, o.n) > 0 || (wall > 0 && wall < o.z - 0.004) || (skin > 0 && skin < o.z - 0.03)) { discard; }
  let r = (o.bends - 1) / (o.bends + 1); let flat = r * r;
  let f = 2 * (flat + (1 - flat) * pow(1 + dot(d, o.n), 5f)); // две поверхности листа
  return vec4f(sky(reflect(d, o.n)), clamp(f, 0f, 0.6));
}
