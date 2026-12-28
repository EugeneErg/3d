// Луч ищет две поверхности. Жидкость – где наполненность переходит через половину: та же граница, что у физики; тонкий слой и твёрдое – по частицам.
// Сколько вещества на его пути – столько света оно и съест.
@group(0) @binding(1) var sceneZ: texture_2d<f32>;
@group(0) @binding(2) var skin: texture_3d<f32>;
@group(0) @binding(3) var soft: sampler;
@group(0) @binding(4) var crust: texture_3d<f32>;
struct Pix { @location(0) z: f32, @location(1) n: vec4f, @location(2) thick: f32, @location(3) firm: vec4f, @location(4) stuff: vec4f, @builtin(frag_depth) deep: f32 }
@vertex fn vs(@builtin(vertex_index) i: u32) -> @builtin(position) vec4f { return sheet(i); }
fn cell(x: vec3f) -> vec3i { return clamp(vec3i(floor(x / eye.size)), vec3i(0), vec3i(eye.cells) - 1); }
fn grains(x: vec3f) -> vec4f { return textureSampleLevel(crust, soft, x / (eye.cells * eye.size), 0); }
// Внутри чего точка: x – жидкость, y – твёрдое; больше нуля – внутри.
fn within(x: vec3f) -> vec2f {
  let s = textureSampleLevel(skin, soft, x / (eye.cells * eye.size), 0); let big = s.x - 0.5001;
  if (eye.fine == 0) { return vec2f(big, -1); }
  let g = grains(x); return vec2f(max(min(big, 0.5 - s.z), g.y), g.x);
}
// Мутность льда, 1/м: пузырьки сидят гнёздами, у каждой частицы своё зерно.
fn cloudy(grain: f32) -> f32 { return 30 + 160 * smoothstep(0.5, 0.68, grain); }
@fragment fn fs(@builtin(position) at: vec4f) -> Pix {
  let way = ray(at.xy / eye.screen); let block = eye.cells * eye.size;
  let a = -eye.at / way; let b = (block - eye.at) / way; let lo = min(a, b); let hi = max(a, b);
  var end = min(hi.x, min(hi.y, hi.z)); let start = max(max(lo.x, max(lo.y, lo.z)), NEAR);
  let wall = textureLoad(sceneZ, vec2i(at.xy), 0).x; if (wall > 0) { end = min(end, wall); }
  if (end <= start) { discard; }
  // Идём из клетки в клетку: в стенке вещества нет, и граница с ней точная, под каким бы углом луч её ни задел.
  let long = length(way); let go = vec3i(sign(way)); let ahead = vec3f(max(go, vec3i(0)));
  var c = cell(eye.at + way * (start + 0.0001 * eye.size)); var t = start; var axis = select(select(2u, 1u, lo.y > lo.z), 0u, lo.x > max(lo.y, lo.z));
  var hit = vec2f(-1); var flat = vec2u(9u); var path = vec2f(0); var milk = 0f; var shut = false;
  for (var k = 0; k < 256 && t < end && !shut; k++) {
    let gate = ((vec3f(c) + ahead) * eye.size - eye.at) / way;
    let next = select(select(2u, 1u, gate.y < gate.z), 0u, gate.x < min(gate.y, gate.z)); let leave = clamp(gate[next], t, end);
    if (textureLoad(skin, c, 0).y < 0.5) {
      var from_ = within(eye.at + way * t); let half = 0.5 * (leave - t);
      for (var part = 0; part < 2; part++) {
        let p = t + half * f32(part); let now = within(eye.at + way * (p + half));
        for (var w = 0u; w < 2u; w++) {
          var step = 0f;
          if (from_[w] > 0 && now[w] > 0) { step = half; } else if (from_[w] > 0 || now[w] > 0) { step = half * max(now[w], from_[w]) / (abs(now[w]) + abs(from_[w])); }
          path[w] += step;
          if (hit[w] < 0 && from_[w] > 0) { hit[w] = p; flat[w] = axis; }
          if (hit[w] < 0 && now[w] > 0) {
            var wetter = p + half; var dry = p;
            for (var m = 0; m < 8; m++) { let mid = 0.5 * (dry + wetter); if (within(eye.at + way * mid)[w] > 0) { wetter = mid; } else { dry = mid; } }
            hit[w] = wetter;
          }
          if (w == 1u && step > 0) { let g = grains(eye.at + way * (p + 0.5 * half)); milk += step * cloudy(g.z); shut = shut || eye.metal > 0 || g.w > 0.5; }
        }
        from_ = now; if (shut) { break; }
      }
    }
    axis = next; t = leave; c[next] += go[next];
    if (any(c < vec3i(0)) || any(c >= vec3i(eye.cells))) { break; }
  }
  if (hit.x < 0 && hit.y < 0) { discard; }
  // Куда смотрит поверхность: у стенки – как стенка, в остальных местах – туда, где вещества меньше.
  var side: array<vec3f, 2>;
  for (var w = 0u; w < 2u; w++) {
    if (hit[w] < 0) { continue; }
    if (flat[w] < 3u) { side[w][flat[w]] = -sign(way[flat[w]]); continue; }
    let x = eye.at + way * hit[w]; let h = eye.size * select(1f, 0.5, w == 1u); var g = vec3f(0);
    for (var q = 0u; q < 3u; q++) { var e = vec3f(0); e[q] = h; g[q] = within(x - e)[w] - within(x + e)[w]; }
    side[w] = normalize(g + vec3f(0, 1e-6, 0));
  }
  let stuff = grains(eye.at + way * (hit.y + 0.3 * eye.size)); let first = select(min(hit.x, hit.y), max(hit.x, hit.y), min(hit.x, hit.y) < 0);
  return Pix(first, vec4f(side[0], max(hit.x, 0f)), path.x * long, vec4f(side[1], max(hit.y, 0f)), vec4f(path.y * long, milk * long, stuff.w, 0), (first - NEAR) * FAR / (FAR - NEAR) / first);
}
