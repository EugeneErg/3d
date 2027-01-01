// Каждая грань: стенка, поверхность или середина жидкости. У поверхности ещё и натяжение.
@group(0) @binding(2) var<storage, read_write> seen: array<vec4f>;    // z – плотность, w – сглаженная наполненность
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> ease: array<vec4f>;   // лёгкость граней; w – вязкость, её посчитал swirl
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
// Сколько скорости даёт грани слой в клетке c, за гранью которого воздух в клетке o. Над слоем поверхность рядом, вбок – давление соседнего места дна.
fn thin(c: vec3u, o: vec3u, e: ptr<function, vec3f>, a: u32) -> f32 {
  let s = sole(c); let over = all(vec3i(o) == vec3i(c) - s); if (over) { (*e)[a] /= surface(0.5, 0f); }
  let x = (vec3f(c) + 0.5) * world.size; let weight = (height(x - vec3f(s) * world.size) - height(x)) / world.size * world.dt; // столько прибавила бы целая клетка воды
  var deep = 0f; if (over || any(sole(o) != vec3i(0))) { deep = layered(select(o, c, over), s); } return (*e)[a] * weight * min(deep - 0.5, 0f);
}
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; }
  let i = node(c); let st = stride(); let me = before[i].w;
  var e = vec3f(0);
  for (var a = 0u; a < 3u; a++) {
    if (me == SOLID || c[a] == 0u) { continue; }
    let j = i - st[a]; let other = before[j].w;
    if (seen[i].w == 0 && seen[j].w == 0) { continue; } // до вещества далеко: скорость здесь никому не нужна
    if (other == SOLID) { continue; }
    if (world.mesh > 0 && ((me == LIQUID && other == OUTSIDE) || (me == OUTSIDE && other == LIQUID))) { continue; }
    // Тяжёлому то же давление даёт меньше скорости. Отсюда плавает и тонет всё само: тяжесть на всех одна.
    e[a] = 1 / between(seen[i].z, seen[j].z); var b = c; b[a] -= 1u;
    if ((me == LIQUID) == (other == LIQUID)) { continue; }
    let wet = me == LIQUID;
    // Слой тоньше половины клетки: поверхность ниже точки давления. Там оно – вес слоя, со знаком минус, а у края, где воды уже нет, – как у слоя нулевой толщины.
    let who = select(b, c, wet); let air = select(c, b, wet); if (seen[node(who)].w <= 0.5) { flow[i][a] += select(-1f, 1f, wet) * thin(who, air, &e, a); continue; }
    e[a] /= surface(seen[select(j, i, wet)].w, seen[select(i, j, wet)].w);
    // Выпуклую поверхность натяжение сжимает: внутри давление выше. У твёрдого стягиваться нечему: форму оно держит само.
    if (atomicLoad(&clump[slot(select(j, i, wet), COUNT)]) > 0) { continue; }
    let extra = world.tension * 0.5 * (bend(c) + bend(b)) * world.dt / (world.density * world.size);
    flow[i][a] += select(-e[a], e[a], wet) * extra;
  }
  ease[i] = vec4f(e, ease[i].w);
}
