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
// Тонкий слой: давление сетки его не видит, его гонит своя энергия – вес на высоту и край, где мокрая стенка дороже сухой. Сколько её в этом месте прибавит ещё капля, в долях веса полной клетки.
// Выше полуклетки уровень держит уже давление. Край набирается за один слой частиц: тоньше него воды не бывает. Обе силы – одна энергия и на самих гранях: частица, что обходит круг, ничего не выигрывает.
fn cost(c: vec3u, s: vec3i, rim: f32) -> f32 { let deep = layered(c, s); return min(deep - 0.5, 0f) + rim * exp(-deep * world.rest); }
fn sheet(c: vec3u, b: vec3u, a: u32) -> f32 {
  let s = sole(c); if (!beside(c, s, a) || before[node(b)].w == SOLID || !beside(b, s, a)) { return 0f; }
  let h = world.size; let x = (vec3f(c) + 0.5) * h; let weight = (height(x - vec3f(s) * h) - height(x)) / h; let edge = edging(select(b, c, flow[node(c)].w >= flow[node(b)].w));
  let rim = edge.x * world.rest / (edge.z * weight * h * h); return weight * world.dt * (cost(b, s, rim) - cost(c, s, rim));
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
    flow[i][a] += sheet(c, b, a);
    if ((me == LIQUID) == (other == LIQUID)) { continue; }
    let wet = me == LIQUID;
    // В тонком слое всё давление уже в его энергии (sheet), а край знает cling. Сетке остаётся почти ноль: верх слоя к точке давления ближе всего, а бока – как вода.
    // Поддавайся они наравне с верхом, вода, оседая, каждый шаг расталкивала бы себя в стороны мимо сцепления.
    if (seen[select(j, i, wet)].w == 0.5) { if (sole(select(b, c, wet))[a] != 0) { e[a] /= surface(0.5, 0f); } continue; }
    e[a] /= surface(seen[select(j, i, wet)].w, seen[select(i, j, wet)].w);
    // Выпуклую поверхность натяжение сжимает: внутри давление выше. У твёрдого стягиваться нечему: форму оно держит само.
    if (atomicLoad(&clump[slot(select(j, i, wet), COUNT)]) > 0) { continue; }
    let extra = world.tension * 0.5 * (bend(c) + bend(b)) * world.dt / (world.density * world.size);
    flow[i][a] += select(-e[a], e[a], wet) * extra;
  }
  ease[i] = vec4f(e, ease[i].w);
}
