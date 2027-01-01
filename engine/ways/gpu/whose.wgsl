// Что за вода в клетке. Книга записана по той клетке, где середина частицы, а лежит вода и на соседних: чья она там, говорят соседи. Книга – у того, кто спрашивает.
fn whose(c: vec3u) -> Mix {
  let m = poured(node(c)); var own = m; if (massOf(&own) > 0) { return m; } var r: Mix;
  for (var n = 0; n < 27; n++) {
    let q = vec3i(c) + vec3i(n % 3, (n / 3) % 3, n / 9) - 1; if (any(q < vec3i(0)) || any(q >= vec3i(world.cells))) { continue; }
    let o = poured(node(vec3u(q))); for (var k = 0u; k < world.kinds; k++) { r.kg[k] += o.kg[k]; } r.heat += o.heat;
  }
  return r;
}
