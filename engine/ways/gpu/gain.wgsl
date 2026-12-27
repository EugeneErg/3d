@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let n = id.x;
  if (n < world.sites || n >= MANY) { return; }
  let k = 8u + n * 8u; var got = array<f32, 5>();
  for (var a = 0u; a < 5u; a++) { got[a] = f32(atomicExchange(&tray[k + a], 0)); }
  if (bubbles[n].alive == 0 || got[0] + got[1] <= 0) { return; }
  var b = bubbles[n];
  let was = b.own + b.vapour;
  b.own += got[0] * 1e-12; b.vapour += got[1] * 1e-12;
  b.at += vec3f(got[2], got[3], got[4]) * 1e-13 / (b.own + b.vapour);
  b.r *= pow((b.own + b.vapour) / max(was, 1e-15), 0.333333); // место складывается
  bubbles[n] = b;
}
