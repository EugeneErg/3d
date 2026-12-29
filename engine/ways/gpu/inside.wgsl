// Под поверхностью ли точка: наполненность вокруг неё не меньше половины. Та же мера, по которой считается давление.
@group(0) @binding(3) var<storage, read_write> seen: array<vec4f>;
fn inside(x: vec3f) -> f32 {
  let s = spot(x, 3u); var sum = 0f; var n = 0f;
  for (var k = 0u; k < 8u; k++) {
    let o = corner(k); let i = node(s.base + o); let w = share(o, s.part);
    if (room[i].x != 1) { sum += w * seen[i].w; n += w; }
  }
  // Наполненность сосчитана по частицам: одной больше или меньше – вот её точность. На столько ниже поверхности частица уже сама по себе.
  return smoothstep(0.5 - 1 / world.rest, 0.5, sum / max(n, 0.0001));
}
