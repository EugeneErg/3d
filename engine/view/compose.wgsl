@group(0) @binding(1) var deep: texture_2d<f32>;
@group(0) @binding(2) var thickness: texture_2d<f32>;
@group(0) @binding(3) var scene: texture_2d<f32>;
@group(0) @binding(4) var sceneZ: texture_2d<f32>;
@group(0) @binding(5) var soft: sampler;
@vertex fn vs(@builtin(vertex_index) i: u32) -> @builtin(position) vec4f { return sheet(i); }

fn sky(d: vec3f) -> vec3f {
  let h = clamp(d.y * 0.5 + 0.5, 0f, 1f);
  let up = mix(vec3f(0.86, 0.91, 0.94), vec3f(0.30, 0.50, 0.70), smoothstep(0.5, 0.95, h));
  let base = mix(vec3f(0.88, 0.90, 0.91), up, smoothstep(0.44, 0.54, h));
  let lamp = smoothstep(0.86, 0.93, dot(d, normalize(vec3f(-0.35, 0.85, 0.40))));
  return base + lamp * 0.9;
}
fn behind(uv: vec2f) -> vec3f {
  let c = textureSampleLevel(scene, soft, uv, 0);
  return mix(sky(normalize(ray(uv))), c.rgb, c.a);
}
fn point(c: vec2i) -> vec4f {
  let z = textureLoad(deep, c, 0).x; let uv = (vec2f(c) + 0.5) / eye.screen;
  return vec4f(ray(uv) * z, z);
}
fn slope(c: vec2i, o: vec2i, p: vec4f) -> vec3f {
  let a = point(c + o); let b = point(c - o);
  let f = a.xyz - p.xyz; let g = p.xyz - b.xyz;
  if (a.w <= 0) { return g; } if (b.w <= 0) { return f; }
  return select(g, f, abs(a.w - p.w) < abs(b.w - p.w));
}
@fragment fn fs(@builtin(position) at: vec4f) -> @location(0) vec4f {
  let c = vec2i(at.xy); let uv = at.xy / eye.screen;
  let back = behind(uv); let p = point(c); let wall = textureLoad(sceneZ, c, 0).x;
  if (p.w <= 0 || (wall > 0 && wall < p.w + eye.radius * 1.1)) { return vec4f(back, 1); }
  let d = normalize(ray(uv));
  var n = normalize(cross(slope(c, vec2i(2, 0), p), slope(c, vec2i(0, -2), p)));
  if (dot(n, d) > 0) { n = -n; }
  // Толщина берётся размытой: иначе видны отдельные частицы.
  var both = vec2f(0); let blur = eye.radius * 1.5 * eye.screen.y / (2 * eye.lens * p.w) / eye.screen;
  for (var k = 0; k < 9; k++) { both += textureSampleLevel(thickness, soft, uv + vec2f(f32(k % 3 - 1), f32(k / 3 - 1)) * blur, 0).xy / 9; }
  let thick = both.x;
  // Преломление: чем толще жидкость и круче поверхность, тем сильнее сдвигается фон.
  let bend = vec2f(dot(n, eye.right), -dot(n, eye.up)) * min(thick, 0.4) * 0.22;
  var through = uv - bend;
  let hit = textureLoad(sceneZ, vec2i(through * eye.screen), 0).x;
  if (hit > 0 && hit < p.w + eye.radius * 1.1) { through = uv; }
  let clear = exp(-vec3f(2.3, 0.55, 0.32) * thick);
  let inside = behind(through) * clear + vec3f(0.03, 0.23, 0.31) * (1 - clear);
  // Пузыри мельче клетки показаны просто белым: чем больше их на пути луча, тем белее.
  let foam = 1 - exp(-both.y * 45);
  let f = 0.02 + 0.98 * pow(1 - max(-dot(d, n), 0f), 5f);
  let r = reflect(d, n);
  let shine = pow(max(dot(r, normalize(vec3f(-0.35, 0.85, 0.40))), 0f), 300f) * 1.5;
  return vec4f(mix(mix(inside, vec3f(0.95, 0.97, 0.98), foam), sky(r), f) + shine, 1);
}
