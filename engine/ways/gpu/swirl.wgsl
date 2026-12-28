// Насколько вязко в каждой клетке: сама жидкость и вихри мельче клетки.
@group(0) @binding(2) var<storage, read_write> seen: array<vec4f>; // x – температура, z – плотность
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>; // скорость до того, как к ней прибавили тяжесть: иначе стенка держала бы падающую воду
@group(0) @binding(6) var<storage, read_write> ease: array<vec4f>; // w – вязкость, м²/с, на плотность в долях налитого: сколько толчка проходит, а не сколько скорости
fn mid(c: vec3i) -> vec3f {
  let q = vec3u(clamp(c, vec3i(0), vec3i(world.cells) - 1)); let i = node(q); let s = stride();
  return 0.5 * (before[i].xyz + vec3f(before[i + s.x].x, before[i + s.y].y, before[i + s.z].z));
}
fn wet(c: vec3i) -> bool { return all(c >= vec3i(0)) && all(c < vec3i(world.cells)) && before[node(vec3u(c))].w == LIQUID; }
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); ease[i].w = 0;
  if (before[i].w != LIQUID || seen[i].z == 0) { return; }
  let q = vec3i(c); let here = mid(q); var g: mat3x3f;
  for (var a = 0u; a < 3u; a++) {
    var e = vec3i(0); e[a] = 1;
    // Там, где с одной стороны не вода, берём разность с другой.
    let up = wet(q + e); let down = wet(q - e);
    g[a] = (select(here, mid(q + e), up) - select(here, mid(q - e), down)) / (world.size * max(f32(up) + f32(down), 1f));
  }
  let s = 0.5 * (g + transpose(g));
  var m: Mix; for (var k = 0u; k < world.kinds; k++) { m.kg[k] = held(i, k); } m.heat = held(i, HEAT);
  let own = blend(&m, seen[i].x);
  ease[i].w = own.viscosity / world.density + seen[i].z * stir(sqrt(2 * (dot(s[0], s[0]) + dot(s[1], s[1]) + dot(s[2], s[2]))));
}
