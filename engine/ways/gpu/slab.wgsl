// Тонкий слой: давление сетки его не видит, его гонит своя энергия – вес на высоту, ½gh², и край, где мокрая стенка дороже сухой. Сила на частицу – точный уклон этой энергии по её месту:
// с теми же весами, с какими частица сама ложится в толщину. Будь веса разные, частица обходила бы круг и возвращалась с прибавкой, и слой дрожал бы вечно (core-liquid, «Откуда энергия»).
// Вес частицы вдоль стенки гладкий, на три клетки: у прежнего, на две, сила менялась скачком в середине клетки.
@group(0) @binding(1) var<storage, read_write> place: array<vec4f>;
@group(0) @binding(2) var<storage, read_write> slab: array<vec4f>; // x – толщина вокруг, клеток; y – цена края; z – что даёт энергии ещё капля в этом столбике, в долях веса полной клетки; w – толщина самого столбика
@group(0) @binding(3) var<storage, read_write> pile: array<atomic<i32>>; // LIQUIDS – сколько частиц в столбике, ROOMS – их цена края
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> mixes: array<Mix>;
@group(0) @binding(8) var<storage, read_write> room: array<vec4f>;
const GRAIN = 1048576f; // толчок за шаг мал, и дробность тут мельче, чем у scatter
fn put(i: u32, v: f32) { atomicAdd(&pile[i], i32(round(v * GRAIN))); }
// Над какой стенкой частица: клетка у стенки и направление к ней. Дальше второй клетки слой уже не тонкий.
struct Footing { at: vec3u, s: vec3i }
fn footing(x: vec3f) -> Footing {
  let c = cellOf(x); let s = sole(c); if (any(s != vec3i(0))) { return Footing(c, s); }
  let g = abs(pull(x)); let a = select(select(2u, 1u, g.y >= g.z), 0u, g.x >= max(g.y, g.z)); var e = vec3i(0); e[a] = select(-1, 1, pull(x)[a] > 0);
  let q = vec3i(c) + e; if (open_(q) && all(sole(vec3u(q)) == e)) { return Footing(vec3u(q), e); } return Footing(c, vec3i(0));
}
fn bodily(i: u32) -> bool { return flow[i].w > max(room[i].w, 0f); } // здесь стоит тело: слой мерить нечем
// Вес частицы в трёх соседних столбиках и его уклон; u – от середины своего, клеток.
fn spreadOf(u: f32) -> vec3f { return vec3f(0.5 * (0.5 - u) * (0.5 - u), 0.75 - u * u, 0.5 * (0.5 + u) * (0.5 + u)); }
fn leanOf(u: f32) -> vec3f { return vec3f(u - 0.5, -2 * u, u + 0.5); }
fn axesOf(s: vec3i) -> vec2i { let a = select(select(2, 1, s.y != 0), 0, s.x != 0); return vec2i((a + 1) % 3, (a + 2) % 3); }
fn from_(x: vec3f, f: Footing) -> vec2f { let r = axesOf(f.s); return vec2f(x[r.x] / world.size - f32(f.at[r.x]), x[r.y] / world.size - f32(f.at[r.y])) - 0.5; }
