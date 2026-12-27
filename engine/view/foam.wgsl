// Пузыри поверх жидкости. Крупные сплющены.
struct Bubble { at: vec3f, alive: f32, v: vec3f, age: f32, r: f32, into: f32, warm: f32, amount: f32, gas: array<f32, 12> }
@group(0) @binding(1) var<storage, read> bubbles: array<Bubble>;
@group(0) @binding(2) var sceneZ: texture_2d<f32>;
@group(0) @binding(3) var deep: texture_2d<f32>;
struct Out { @builtin(position) at: vec4f, @location(0) q: vec2f, @location(1) z: f32, @location(2) r: f32 }
@vertex fn vs(@builtin(vertex_index) i: u32, @builtin(instance_index) p: u32) -> Out {
  let q = array<vec2f, 6>(vec2f(-1,-1), vec2f(1,-1), vec2f(1,1), vec2f(-1,-1), vec2f(1,1), vec2f(-1,1))[i];
  let b = bubbles[p]; let flat = mix(1f, 0.6, smoothstep(0.001, 0.006, b.r)); let wide = 1 / sqrt(flat);
  var s = seen(b.at); s = vec3f(s.xy + q * vec2f(wide, flat) * b.r * b.alive, s.z);
  return Out(onScreen(s), q, s.z, b.r);
}
@fragment fn fs(o: Out) -> @location(0) vec4f {
  let d = dot(o.q, o.q); if (d > 1) { discard; }
  let c = vec2i(o.at.xy); let wall = textureLoad(sceneZ, c, 0).x; let skin = textureLoad(deep, c, 0).x;
  if (wall > 0 && wall < o.z - o.r) { discard; }
  // Край отражает всё, середина прозрачна, сверху блик. Чем глубже, тем синее.
  let rim = pow(d, 2.5); let up = o.q.y;
  let sunk = select(0f, max(o.z - skin, 0f), skin > 0);
  let glare = smoothstep(0.35, 0f, distance(o.q, vec2f(-0.3, 0.45)));
  var colour = mix(vec3f(0.80, 0.92, 0.96), vec3f(0.30, 0.52, 0.62), rim * (0.6 - 0.4 * up)) + glare * 0.5;
  colour = mix(vec3f(0.10, 0.42, 0.52), colour, exp(-sunk * 5));
  return vec4f(colour, clamp(0.22 + 0.6 * rim + 0.6 * glare, 0f, 0.95) * smoothstep(1f, 0.92, d));
}
