@group(0) @binding(1) var<storage, read> place: array<vec4f>;
struct Out { @builtin(position) at: vec4f, @location(0) q: vec2f, @location(1) z: f32 }
@vertex fn vs(@builtin(vertex_index) i: u32, @builtin(instance_index) p: u32) -> Out {
  let q = array<vec2f, 6>(vec2f(-1,-1), vec2f(1,-1), vec2f(1,1), vec2f(-1,-1), vec2f(1,1), vec2f(-1,1))[i];
  var s = seen(place[p].xyz); s = vec3f(s.xy + q * eye.radius, s.z);
  return Out(onScreen(s), q, s.z);
}
struct Pix { @location(0) z: f32, @builtin(frag_depth) deep: f32 }
@fragment fn front(o: Out) -> Pix {
  let r = dot(o.q, o.q); if (r > 1) { discard; }
  let z = o.z - eye.radius * sqrt(1 - r);
  return Pix(z, (z - NEAR) * FAR / (FAR - NEAR) / z);
}
@fragment fn thick(o: Out) -> @location(0) f32 {
  let r = dot(o.q, o.q); if (r > 1) { discard; }
  return eye.radius * 0.9 * (1 - r) ;
}
