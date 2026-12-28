// Картинка: луч из каждой точки экрана идёт сквозь мир тем же путём, каким ходит свет.
@vertex fn vs(@builtin(vertex_index) i: u32) -> @builtin(position) vec4f { return sheet(i); }
struct Pix { @location(0) light: vec4f, @location(1) first: f32 }
@fragment fn fs(@builtin(position) at: vec4f) -> Pix {
  let d = normalize(ray(at.xy / eye.screen)); left = vec3f(1); got = vec3f(0); gathers = true;
  let e = travel(eye.at, d, true, 6); var c = vec3f(0);
  if (e.which == -2) { c = sky(e.x, e.d, 1e9); }
  else {
    let r = reflect(e.d, e.n); let near = e.x + e.n * 0.001;
    if (e.which == -3) {
      let own = select(eye.tint.rgb, eye.other.rgb, eye.metal == 0); let wet = grains(e.x - e.n * 0.3 * eye.size).x <= 0;
      // Жидкий металл – чистое зеркало, застывший – зеркало матовое.
      c = own * select(mix(light(e.x, e.n) / PI, glance(near, r), 0.35), glance(near, r), wet || eye.fine == 0);
    } else { c = solid(e.which, e.x, e.d, e.n); if (e.which >= 0 && bars[e.which].high.w > 0) { c = mix(c, bars[e.which].tint.rgb * glance(near, r), bars[e.which].high.w); } }
    c += sky(eye.at, d, e.first);
  }
  return Pix(vec4f(got + left * c, 1), e.first * dot(d, eye.ahead));
}
