@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let n = id.x;
  if (n >= MANY) { return; }
  let q = 16u + n * 16u; var got = array<f32, 13>();
  for (var a = 0u; a < 13u; a++) { got[a] = f32(atomicExchange(&tray[q + a], 0)); }
  if (bubbles[n].alive == 0 || got[9] <= 0) { return; }
  var b = bubbles[n]; let was = b.amount;
  for (var k = 0u; k < world.kinds; k++) { b.gas.kg[k] += got[k] * kgUnit(); }
  b.gas.heat += got[HEAT] * world.joule; gauge(&b);
  b.at += vec3f(got[10], got[11], got[12]) * 1e-13 / (was + got[9] * 1e-12);
  b.r *= pow(b.amount / max(was, 1e-15), 0.333333); // место складывается
  bubbles[n] = b;
}
