// Вода: луч ищет место, где наполненность переходит через половину, – ту же поверхность, что видит физика.
// Сколько воды на его пути – столько света она и съест.
@group(0) @binding(1) var sceneZ: texture_2d<f32>;
@group(0) @binding(2) var skin: texture_3d<f32>;
@group(0) @binding(3) var soft: sampler;
struct Pix { @location(0) z: f32, @location(1) n: vec4f, @location(2) thick: f32, @builtin(frag_depth) deep: f32 }
@vertex fn vs(@builtin(vertex_index) i: u32) -> @builtin(position) vec4f { return sheet(i); }
fn level(x: vec3f) -> f32 { return textureSampleLevel(skin, soft, x / (eye.cells * eye.size), 0).x; }
fn cell(x: vec3f) -> vec3i { return clamp(vec3i(floor(x / eye.size)), vec3i(0), vec3i(eye.cells) - 1); }
fn wet(x: vec3f) -> f32 { return level(x) - 0.5001; }
@fragment fn fs(@builtin(position) at: vec4f) -> Pix {
  let way = ray(at.xy / eye.screen); let block = eye.cells * eye.size;
  let a = -eye.at / way; let b = (block - eye.at) / way; let lo = min(a, b); let hi = max(a, b);
  var end = min(hi.x, min(hi.y, hi.z)); let start = max(max(lo.x, max(lo.y, lo.z)), NEAR);
  let wall = textureLoad(sceneZ, vec2i(at.xy), 0).x; if (wall > 0) { end = min(end, wall); }
  if (end <= start) { discard; }
  // Идём из клетки в клетку: в стенке воды нет, и граница с ней точная, под каким бы углом луч её ни задел.
  let long = length(way); let go = vec3i(sign(way)); let ahead = vec3f(max(go, vec3i(0)));
  var c = cell(eye.at + way * (start + 0.0001 * eye.size)); var t = start; var axis = select(select(2u, 1u, lo.y > lo.z), 0u, lo.x > max(lo.y, lo.z));
  var thick = 0f; var firm = 0f; var hit = -1f; var flat = false;
  for (var k = 0; k < 256 && t < end; k++) {
    let gate = ((vec3f(c) + ahead) * eye.size - eye.at) / way;
    let next = select(select(2u, 1u, gate.y < gate.z), 0u, gate.x < min(gate.y, gate.z)); let leave = clamp(gate[next], t, end);
    let here = textureLoad(skin, c, 0);
    if (here.y < 0.5) {
      var from_ = wet(eye.at + way * t); let half = 0.5 * (leave - t); var ice = 0f;
      if (hit < 0 && from_ > 0) { hit = t; flat = true; }
      for (var part = 0; part < 2; part++) {
        let p = t + half * f32(part); let now = wet(eye.at + way * (p + half));
        if (from_ > 0 && now > 0) { ice += half; } else if (from_ > 0 || now > 0) { ice += half * max(now, from_) / (abs(now) + abs(from_)); }
        if (hit < 0 && now > 0) {
          hit = p + half; var dry = p;
          for (var m = 0; m < 9; m++) { let mid = 0.5 * (dry + hit); if (wet(eye.at + way * mid) > 0) { hit = mid; } else { dry = mid; } }
        }
        from_ = now;
      }
      thick += ice; if (ice > 0) { firm += ice * textureSampleLevel(skin, soft, (eye.at + way * (t + half)) / block, 0).z; }
    }
    if (hit < 0) { axis = next; }
    t = leave; c[next] += go[next];
    if (any(c < vec3i(0)) || any(c >= vec3i(eye.cells))) { break; }
  }
  if (hit < 0) { discard; }
  // Куда смотрит поверхность: у стенки – как стенка, в остальных местах – туда, где воды меньше.
  let x = eye.at + way * hit; var side = vec3f(0);
  if (flat) { side[axis] = -sign(way[axis]); } else {
    let h = eye.size; let e = vec3f(1, 0, 0) * h; let f = vec3f(0, 1, 0) * h; let g = vec3f(0, 0, 1) * h;
    side = -vec3f(level(x + e) - level(x - e), level(x + f) - level(x - f), level(x + g) - level(x - g));
  }
  // Сквозь прозрачное видно всё застывшее на пути луча, метры; у металла – только то, что сверху, доля.
  let top = textureSampleLevel(skin, soft, (x + normalize(way) * eye.size * 0.5) / block, 0).z;
  return Pix(hit, vec4f(normalize(side + vec3f(0, 1e-6, 0)), select(firm * long, top, eye.metal > 0)), thick * long, (hit - NEAR) * FAR / (FAR - NEAR) / hit);
}
