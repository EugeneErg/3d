@group(0) @binding(1) var deep: texture_2d<f32>;
@group(0) @binding(2) var thickness: texture_2d<f32>;
@group(0) @binding(3) var scene: texture_2d<f32>;
@group(0) @binding(4) var sceneZ: texture_2d<f32>;
@group(0) @binding(5) var soft: sampler;
@group(0) @binding(6) var facing: texture_2d<f32>;
@vertex fn vs(@builtin(vertex_index) i: u32) -> @builtin(position) vec4f { return sheet(i); }

fn behind(uv: vec2f) -> vec3f {
  let c = textureSampleLevel(scene, soft, uv, 0);
  return mix(sky(normalize(ray(uv))), c.rgb, c.a);
}
@fragment fn fs(@builtin(position) at: vec4f) -> @location(0) vec4f {
  let c = vec2i(at.xy); let uv = at.xy / eye.screen;
  let back = behind(uv); let z = textureLoad(deep, c, 0).x; let wall = textureLoad(sceneZ, c, 0).x;
  if (z <= 0 || (wall > 0 && wall < z)) { return vec4f(back, 1); }
  let d = normalize(ray(uv));
  var n = normalize(textureLoad(facing, c, 0).xyz); if (dot(n, d) > 0) { n = -n; }
  let thick = textureLoad(thickness, c, 0).x;
  // Преломление: чем толще жидкость и круче поверхность, тем сильнее сдвигается фон.
  let bend = vec2f(dot(n, eye.right), -dot(n, eye.up)) * min(thick, 0.4) * 0.22;
  var through = uv - bend;
  let hit = textureLoad(sceneZ, vec2i(through * eye.screen), 0).x;
  if (hit > 0 && hit < z) { through = uv; }
  let clear = exp(-eye.dims * thick); let firm = max(textureLoad(facing, c, 0).w, 0f); // у металла доля застывшего сверху, у прозрачного – сколько его на пути луча, м
  let inside = behind(through) * clear + vec3f(0.03, 0.23, 0.31) * (1 - clear);
  let f = 0.02 + 0.98 * pow(1 - max(-dot(d, n), 0f), 5f);
  let r = reflect(d, n); let lit = eye.tint.rgb * (0.45 + 0.55 * max(dot(n, normalize(vec3f(-0.35, 0.85, 0.40))), 0f)) * mix(1f, 0.6, eye.dusk);
  // Металл света не пропускает: жидкий – зеркало, застывший – матовый.
  if (eye.metal > 0) { return vec4f(mix(eye.tint.rgb * sky(r), lit, 0.75 * min(firm, 1f)), 1); }
  let shine = pow(max(dot(r, normalize(vec3f(-0.35, 0.85, 0.40))), 0f), 300f) * 1.5;
  // Кристаллики рассеивают свет: чем толще застывшее, тем белее.
  let body = mix(inside, lit, 0.85 * (1 - exp(-firm * 200)));
  return vec4f(mix(body, sky(r), f) + shine, 1);
}
