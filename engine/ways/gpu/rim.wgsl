// Грань a клетки c и кусок. Есть жидкость – спрашиваем две клетки у грани. Нет ни её, ни частиц куска – кусок заходит сюда краем: он ближайший.
@group(0) @binding(7) var<storage, read_write> seen: array<vec4f>; // z – плотность жидкости
fn dry(c: vec3u, i: u32, a: u32) -> bool { let j = i - stride()[a]; return seen[i].z == 0 && seen[j].z == 0; }
fn keeper(c: vec3u, i: u32, a: u32) -> u32 {
  let j = i - stride()[a]; let k = holder(i, j); if (weightAt(k) > 0 || !dry(c, i, a)) { return k; }
  for (var n = 0u; n < 12u; n++) {
    var q = vec3i(c); q[a] -= i32(n / 6u); q[(n % 6u) / 2u] += select(-1, 1, (n & 1u) == 1u);
    if (any(q < vec3i(0)) || any(q >= vec3i(world.cells))) { continue; }
    let near = node(vec3u(q)); if (weightAt(near) > 0) { return near; }
  }
  return k;
}
fn edge(c: vec3u, i: u32, a: u32) -> f32 {
  if (dry(c, i, a)) { return select(0f, 1f, weightAt(keeper(c, i, a)) > 0); }
  return shut(i, i - stride()[a]);
}
