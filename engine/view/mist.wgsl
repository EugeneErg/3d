// Туман: луч идёт сквозь клетки и набирает свет, рассеянный каплями.
@group(0) @binding(1) var sceneZ: texture_2d<f32>;
@group(0) @binding(2) var deep: texture_2d<f32>;
@group(0) @binding(3) var haze: texture_3d<f32>;
@group(0) @binding(4) var soft: sampler;
@vertex fn vs(@builtin(vertex_index) i: u32) -> @builtin(position) vec4f { return sheet(i); }
@fragment fn fs(@builtin(position) at: vec4f) -> @location(0) vec4f {
  let way = ray(at.xy / eye.screen); let block = eye.cells * eye.size;
  let a = -eye.at / way; let b = (block - eye.at) / way; let lo = min(a, b); let hi = max(a, b);
  var end = min(hi.x, min(hi.y, hi.z)); let start = max(max(lo.x, max(lo.y, lo.z)), 0f);
  let wall = textureLoad(sceneZ, vec2i(at.xy), 0).x; let skin = textureLoad(deep, vec2i(at.xy), 0).x;
  if (skin > 0) { end = min(end, skin); } if (wall > start) { end = min(end, wall); }
  if (end <= start) { discard; }
  const N = 28; let d = (end - start) / f32(N); let long = d * length(way);
  // Начало каждого луча сбито: иначе видны слои.
  var t = start + d * fract(52.9829189 * fract(dot(floor(at.xy), vec2f(0.06711056, 0.00583715))));
  var free = 1f; var sum = vec3f(0);
  for (var k = 0; k < N; k++) {
    let g = textureSampleLevel(haze, soft, (eye.at + way * t) / block, 0); t += d;
    if (g.x < 0.01) { continue; }
    let stop = 1 - exp(-g.x * long);
    sum += free * stop * mix(vec3f(0.62, 0.70, 0.78), vec3f(1.0, 0.99, 0.97), g.y); free *= 1 - stop;
  }
  if (free > 0.998) { discard; }
  return vec4f(sum, 1 - free);
}
