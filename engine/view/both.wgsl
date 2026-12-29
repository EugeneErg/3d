// Вода и тела вместе: луч идёт сквозь воду, пока не встретит её край или тело, что раньше.
fn through(p: vec3f, d: vec3f, m: u32, end: f32) -> Hit {
  if (m >= HARD) {
    // Из тела луч выходит в воздух или в воду: спрашиваем сразу за гранью.
    var h = throughBody(p, d, m, end); if (h.into != 9u && what(h.x - h.n * 0.05 * eye.size, VOID) == FLOWS) { h.into = FLOWS; } return h;
  }
  let h = throughBody(p, d, VOID, end); let w = throughWater(p, d, m, h.t); if (w.into != 9u) { return w; } return h;
}
fn faceAt(x: vec3f, n: vec3f) -> Face { return faceOfBody(x, n); }
