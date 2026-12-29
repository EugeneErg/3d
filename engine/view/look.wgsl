// Картинка: луч из каждой точки экрана идёт сквозь мир тем же путём, каким ходит свет.
@group(0) @binding(11) var owner: texture_3d<u32>;
@group(0) @binding(12) var<storage, read> place: array<vec4f>;
@group(0) @binding(13) var<storage, read> shape: array<vec4f>;
// Цвет непрозрачного тела в точке x: по ближайшей его частице узнаём, где эта точка была, пока тело не двигалось.
fn drawnAt(x: vec3f, plain: vec4f, which: u32) -> vec4f {
  let n = vec3i(textureDimensions(owner)); let c = vec3i(floor(x / (eye.cells * eye.size) * vec3f(n))); var near = 9; var p = 0u;
  for (var k = 0; k < 27; k++) { let o = vec3i(k % 3, (k / 3) % 3, k / 9) - 1; let l = dot(o, o); if (l >= near) { continue; } let q = textureLoad(owner, clamp(c + o, vec3i(0), n - 1), 0).x; if (q > 0) { near = l; p = q; } }
  if (p == 0) { return plain; } p -= 1u; let turn = shape[p * 3u + 2u]; let d = x - place[p].xyz; let back = d + 2 * cross(-turn.xyz, cross(-turn.xyz, d) + turn.w * d);
  return vec4f(grainOf(which, plain.rgb, shape[p * 3u + 1u].xyz + back, footOf(length(x - eye.at))), plain.w);
}
@vertex fn vs(@builtin(vertex_index) i: u32) -> @builtin(position) vec4f { return sheet(i); }
@fragment fn fs(@builtin(position) at: vec4f) -> @location(0) vec4f {
  let d = normalize(ray(at.xy / eye.screen)); left = vec3f(1); got = vec3f(0); gathers = true;
  let e = travel(eye.at, d, true, 6); var c = vec3f(0);
  if (e.which == -2) { c = sky(e.x, e.d, 1e9); }
  else {
    let r = reflect(e.d, e.n); let near = e.x + e.n * 0.001;
    if (e.which == -3) {
      // Металл – зеркало: жидкий чистое, твёрдый шершавое. Остальное непрозрачное – матовое.
      let in_ = e.x - e.n * 0.3 * eye.size;
      if (met != DARK) { c = eye.tint.rgb * glance(near, r); } else {
        let kind = u32(darkAt(in_).y); let what_ = drawnAt(e.x, eye.kinds[kind], u32(eye.drawn[kind / 4u][kind % 4u]));
        if (what_.w >= 2) { c = what_.rgb * rough_(near, e.d, e.n, max(what_.w - 2, 0.03)); } else { c = what_.rgb * light(e.x, e.n) / PI; }
        // Раскалённое светится само; сколько поверхность не отражает, столько и излучает (Кирхгоф).
        c += (1 - what_.rgb) * eye.burn / (exp(min(eye.waves / max(warmOf(in_), 1f), vec3f(80))) - 1);
      }
    } else { c = solid(e.which, e.x, e.d, e.n); if (e.which >= 0 && bars[e.which].high.w > 0) { c = bars[e.which].tint.rgb * rough_(near, e.d, e.n, bars[e.which].high.w); } }
    c += sky(eye.at, d, e.first);
  }
  return vec4f(developed(got + left * c), 1);
}
