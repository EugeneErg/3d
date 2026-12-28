// Каждая грань: стенка, поверхность или середина жидкости. У поверхности ещё и натяжение.
@group(0) @binding(2) var<storage, read_write> seen: array<vec4f>;    // w – сглаженная наполненность
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> ease: array<vec4f>;   // лёгкость граней, приток
@group(0) @binding(3) var<storage, read_write> clump: array<i32>; // вторая ячейка из 24 – сколько здесь частиц, держащих форму
// Наполненность по соседству. За стенкой жидкости нет и мерить там нечего: берём её зеркально, по эту сторону.
// Иначе вода видела бы сквозь тонкую стенку воздух снаружи и текла бы вдоль стекла сама собой.
fn at(c: vec3i) -> vec2f {
  let i = node(vec3u(clamp(c, vec3i(0), vec3i(world.cells) - 1)));
  return select(vec2f(seen[i].w, 1), vec2f(0), before[i].w == SOLID);
}
fn full(c: vec3i, o: vec3i) -> f32 {
  let there = at(c + o); if (there.y > 0) { return there.x; }
  var sum = vec2f(0);
  for (var a = 0; a < 3; a++) { if (o[a] != 0) { var b = o; b[a] = 0; if (any(b != vec3i(0))) { sum += at(c + b); } } }
  return select(seen[node(vec3u(c))].w, sum.x / sum.y, sum.y > 0);
}
// Насколько поверхность выпукла, 1/м. У шара радиуса R это 2/R.
fn bend(q: vec3u) -> f32 {
  let c = vec3i(q); let x = vec3i(1, 0, 0); let y = vec3i(0, 1, 0); let z = vec3i(0, 0, 1); let m = seen[node(q)].w;
  let a = vec3f(full(c, x), full(c, y), full(c, z)); let b = vec3f(full(c, -x), full(c, -y), full(c, -z));
  let g = (a - b) * 0.5; let two = a + b - 2 * m; let l = length(g);
  if (l < 0.05) { return 0f; }
  let xy = (full(c, x + y) - full(c, x - y) - full(c, -x + y) + full(c, -x - y)) * 0.25;
  let yz = (full(c, y + z) - full(c, y - z) - full(c, -y + z) + full(c, -y - z)) * 0.25;
  let zx = (full(c, z + x) - full(c, z - x) - full(c, -z + x) + full(c, -z - x)) * 0.25;
  let inner = dot(g * g, two) + 2 * (g.x * g.y * xy + g.y * g.z * yz + g.z * g.x * zx);
  return clamp((inner / (l * l) - (two.x + two.y + two.z)) / l, -1f, 1f) / world.size;
}
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; }
  let i = node(c); let st = stride(); let me = before[i].w;
  var e = vec3f(0);
  for (var a = 0u; a < 3u; a++) { flow[i][a] += ease[i][a]; } // что прибавило трение слоёв
  for (var a = 0u; a < 3u; a++) {
    if (me == SOLID || c[a] == 0u) { continue; }
    let j = i - st[a]; let other = before[j].w;
    if (other == SOLID) { continue; }
    if (world.mesh > 0 && ((me == LIQUID && other == OUTSIDE) || (me == OUTSIDE && other == LIQUID))) { continue; }
    e[a] = 1f; var b = c; b[a] -= 1u;
    if ((me == LIQUID) == (other == LIQUID)) { continue; }
    let wet = me == LIQUID;
    e[a] = 1 / surface(seen[select(j, i, wet)].w, seen[select(i, j, wet)].w);
    // Выпуклую поверхность натяжение сжимает: внутри давление выше. У твёрдого стягиваться нечему: форму оно держит само.
    if (clump[select(j, i, wet) * 24u + 1u] > 0) { continue; }
    let extra = world.tension * 0.5 * (bend(c) + bend(b)) * world.dt / (world.density * world.size);
    flow[i][a] += select(-e[a], e[a], wet) * extra;
  }
  ease[i] = vec4f(e, 0);
}
