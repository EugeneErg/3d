// Картинка: луч из каждой точки экрана идёт сквозь мир тем же путём, каким ходит свет.
@vertex fn vs(@builtin(vertex_index) i: u32) -> @builtin(position) vec4f { return sheet(i); }
@fragment fn fs(@builtin(position) at: vec4f) -> @location(0) vec4f {
  let d = normalize(ray(at.xy / eye.screen)); left = vec3f(1); got = vec3f(0); gathers = true;
  let e = travel(eye.at, d, true, 6); var c = vec3f(0);
  if (e.which == -2) { c = sky(e.x, e.d, 1e9); }
  else {
    let r = reflect(e.d, e.n); let near = e.x + e.n * 0.001;
    if (e.which == -3) {
      // Металл – зеркало: жидкий чистое, застывший матовое. Остальное непрозрачное – матовое.
      let in_ = e.x - e.n * 0.3 * eye.size; let wet = grains(in_).x <= 0; let what_ = select(lookOf(in_), vec4f(eye.tint.rgb, 2), wet); let matt = light(e.x, e.n) / PI;
      c = what_.rgb * select(matt, select(mix(matt, glance(near, r), what_.w - 2), glance(near, r), wet), what_.w > 1.5);
      // Раскалённое светится само; сколько поверхность не отражает, столько и излучает (Кирхгоф).
      if (!wet) { c += (1 - what_.rgb) * eye.burn / (exp(min(eye.waves / max(warmOf(in_), 1f), vec3f(80))) - 1); }
    } else { c = solid(e.which, e.x, e.d, e.n); if (e.which >= 0 && bars[e.which].high.w > 0) { c = mix(c, bars[e.which].tint.rgb * glance(near, r), bars[e.which].high.w); } }
    c += sky(eye.at, d, e.first);
  }
  return vec4f(developed(got + left * c), 1);
}
