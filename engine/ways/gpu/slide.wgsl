// Вдоль стенки жидкость скользит: слой, который к ней прилип, намного тоньше клетки.
// Скорость на гранях внутри стенки берём у соседних граней в жидкости, иначе стенка тормозила бы на целую клетку вглубь.
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> ease: array<vec4f>;
@group(0) @binding(8) var<storage, read_write> room: array<vec4f>;
fn hard(c: vec3i) -> bool { return any(c < vec3i(0)) || any(c >= vec3i(world.cells)) || room[node(vec3u(c))].x == 1; }
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; }
  let i = node(c); let q = vec3i(c);
  for (var a = 0u; a < 3u; a++) {
    var e = vec3i(0); e[a] = 1;
    if (!hard(q) || !hard(q - e)) { continue; }
    var sum = 0f; var n = 0f;
    for (var k = 0u; k < 4u; k++) {
      let b = (a + 1u + k / 2u) % 3u; var o = q; o[b] += select(-1, 1, (k & 1u) == 1u);
      if (any(o < vec3i(0)) || any(o > vec3i(world.cells))) { continue; }
      let j = node(vec3u(o));
      if (ease[j][a] > 0) { sum += flow[j][a]; n += 1; }
    }
    if (n > 0) { flow[i][a] = sum / n; }
  }
}
