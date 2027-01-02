// Картинка: луч из каждой точки экрана идёт сквозь мир тем же путём, каким ходит свет.
@vertex fn vs(@builtin(vertex_index) i: u32) -> @builtin(position) vec4f { return sheet(i); }
@fragment fn fs(@builtin(position) at: vec4f) -> @location(0) vec4f {
  let d = normalize(ray(at.xy / eye.screen)); left = vec3f(1); got = vec3f(0); gathers = true;
  let e = travel(eye.at, d, true, 6); var c = vec3f(0);
  if (e.which == -2) { c = sky(e.x, e.d, 1e9); }
  else {
    let r = reflect(e.d, e.n); let near = e.x + e.n * 0.001;
    if (e.which == -3) {
      // Металл – зеркало: жидкий чистое, твёрдый шершавое. Остальное непрозрачное – матовое.
      if (met != DARK) { c = eye.tint.rgb * glance(near, r); } else {
        let what_ = faceAt(e.x, e.n);
        if (what_.tint.w >= 2) { c = what_.tint.rgb * rough_(near, e.d, e.n, max(what_.tint.w - 2, 0.03)); } else { c = what_.tint.rgb * light(e.x, what_.n) / PI; }
        // Раскалённое светится само; сколько поверхность не отражает, столько и излучает (Кирхгоф).
        c += (1 - what_.tint.rgb) * eye.burn / (exp(min(eye.waves / max(what_.warm, 1f), vec3f(80))) - 1);
      }
    } else { c = solid(e.which, e.x, e.d, e.n); if (e.which >= 0 && bars[e.which].high.w > 0) { c = bars[e.which].tint.rgb * rough_(near, e.d, e.n, bars[e.which].high.w); } }
    c += sky(eye.at, d, e.first);
  }
  return vec4f(developed(got + left * c), 1);
}
