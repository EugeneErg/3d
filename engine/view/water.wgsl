// Вода: луч ищет место, где наполненность переходит через половину, – ту же поверхность, что видит физика.
// Сколько воды на его пути – столько света она и съест.
@group(0) @binding(1) var sceneZ: texture_2d<f32>;
@group(0) @binding(2) var skin: texture_3d<f32>;
@group(0) @binding(3) var soft: sampler;
struct Pix { @location(0) z: f32, @location(1) n: vec4f, @location(2) thick: f32, @builtin(frag_depth) deep: f32 }
@vertex fn vs(@builtin(vertex_index) i: u32) -> @builtin(position) vec4f { return sheet(i); }
fn level(x: vec3f) -> f32 { return textureSampleLevel(skin, soft, x / (eye.cells * eye.size), 0).x; }
fn cell(x: vec3f) -> vec3i { return clamp(vec3i(floor(x / eye.size)), vec3i(0), vec3i(eye.cells) - 1); }
// Больше нуля – вода. В стенке воды нет, и граница с ней ровная.
fn wet(x: vec3f) -> f32 {
  let l = level(x) - 0.5;
  if (l > 0 && textureLoad(skin, cell(x), 0).y > 0.5) { return -l; }
  return l;
}
@fragment fn fs(@builtin(position) at: vec4f) -> Pix {
  let way = ray(at.xy / eye.screen); let block = eye.cells * eye.size;
  let a = -eye.at / way; let b = (block - eye.at) / way; let lo = min(a, b); let hi = max(a, b);
  var end = min(hi.x, min(hi.y, hi.z)); let start = max(max(lo.x, max(lo.y, lo.z)), NEAR);
  let wall = textureLoad(sceneZ, vec2i(at.xy), 0).x; if (wall > 0) { end = min(end, wall); }
  if (end <= start) { discard; }
  let long = length(way); let n = min(i32(ceil((end - start) * long / eye.size)), 160); let d = (end - start) / f32(n);
  var thick = 0f; var hit = -1f; var dry = 0f; var was = -1f;
  for (var k = 0; k <= n; k++) {
    let t = start + d * f32(k); let now = wet(eye.at + way * t);
    if (k > 0 && (now > 0 || was > 0)) {
      if (now > 0 && was > 0) { thick += d; } else { thick += d * max(now, was) / (abs(now) + abs(was)); }
    }
    if (hit < 0 && now > 0) {
      hit = t; dry = t;
      if (k > 0) {
        dry = t - d;
        for (var m = 0; m < 9; m++) { let half = 0.5 * (dry + hit); if (wet(eye.at + way * half) > 0) { hit = half; } else { dry = half; } }
      }
    }
    was = now;
  }
  if (hit < 0) { discard; }
  // Куда смотрит поверхность: у стенки – как стенка, в остальных местах – туда, где воды меньше.
  let x = eye.at + way * hit; let off = abs(fract(x / eye.size + 0.5) - 0.5); var side = vec3f(0);
  if (level(x) > 0.51) {
    let a = select(select(2u, 1u, off.y < off.z), 0u, off.x < min(off.y, off.z)); side[a] = -sign(way[a]);
  } else {
    let h = eye.size; let e = vec3f(1, 0, 0) * h; let f = vec3f(0, 1, 0) * h; let g = vec3f(0, 0, 1) * h;
    side = -vec3f(level(x + e) - level(x - e), level(x + f) - level(x - f), level(x + g) - level(x - g));
  }
  return Pix(hit, vec4f(normalize(side + vec3f(0, 1e-6, 0)), 0), thick * long, (hit - NEAR) * FAR / (FAR - NEAR) / hit);
}
