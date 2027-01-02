// Общий вид мира для всех шагов: размеры, вещества и что где лежит.
const HEAT = 8u;
// Паспорт вещества. Кривые, фазы и давление пара считаются из него.
struct Kind {
  density: f32, molar: f32, melts: f32, boils: f32,
  fusion: f32, vaporization: f32, heatSolid: f32, heatLiquid: f32,
  heatGas: f32, conductsSolid: f32, conducts: f32, conductsGas: f32,
  swells: f32, viscosity: f32, loosens: f32, emits: f32, // emits – какую долю теплового света поверхность поглощает и излучает (Кирхгоф)
  escapes: f32, packs: f32, // во сколько раз давление пара отличается от того, что следует из точки кипения; 0 – не испаряется; плотность твёрдого
  draws: f32, clings: f32, tension: f32, oily: f32,
  speck: f32, grit: f32, // поперечник крупинки, когда вещество висит в воздухе, м (ноль – у капель тумана: их размер считается), и плотность самой крупинки
  bead: f32, // из каких шариков сложена крупинка, м: у копоти это гроздь, у прочих – она сама
  blank_0: f32, blank_1: f32, blank_2: f32,
  // натяжение, Н/м; единица – растворяется в масле, ноль – в воде; край на стенке, Н/м: как тянет лужу к себе и сколько держит сверх того, пока не сдвинется
}
// Источник в воздухе: место и радиус; скорость и температура, К; вещество, кг/с, единица на сумму долей его клеток, у первого – сколько всего источников.
struct Puff { at: vec4f, speed: vec4f, what: vec4f }
struct World {
  cells: vec3u, count: u32,
  gravity: vec3f, dt: f32,
  size: f32, rest: f32, mesh: f32, handRadius: f32,
  hand: vec4f, handSpeed: vec4f,
  density: f32, outside: f32, whole: f32, kinds: u32, // налитое, кг/м³; давление снаружи, атм; кг жидкости в полной клетке; сколько веществ
  pulls: array<vec4f, 4>,                    // место и сила каждого притягивающего тела
  tension: f32, blank: f32, time: f32, warm: f32, // warm – есть ли в сцене тёплое и холодное; если нет, частицам нечем обмениваться
  outsideWarmth: f32, lapse: f32, dust: f32, gap: f32, // температура снаружи; сколько секунд прошло с прошлого обмена; пылинок в кубометре, на них садится туман; щель под крышкой
  joule: f32, sumKg: f32, sumJoule: f32, warming: f32, // единицы книги и сверки; сколько секунд прошло для тепла: в сцене с ускорением больше, чем lapse
  handWay: vec4f, // куда вытянута рука и какое ускорение ей по силам, м/с²
  kind: array<Kind, 8>,
  air: array<vec4f, 2>, // доли молекул каждого вещества в воздухе снаружи
  cores: vec4f, // радиусы притягивающих шаров, м
  wind: vec4f, // ветер снаружи, м/с; w – дует ли
  homes: vec4u, // x – сколько страниц в книге у клетки: одна для текучего, вторая – где бывает твёрдое; y – бывают ли здесь тела
  puffs: array<Puff, 4>,
}
const DRY = -1f; // и ниже: DRY минус доля клетки, что заняло тело
const AIR = 0f; const LIQUID = 1f; const SOLID = 2f; const OUTSIDE = 3f;
@group(0) @binding(0) var<uniform> world: World;
// room: x – что стоит (1 стенка, 2 край мира), y – у стенки подведённая мощность, Вт/м², у жидкости давление без ударов, Па, z – место под пузырями, w – толщина стенки, м, у свободной клетки – сколько в ней текучего, доля; DRY – в ней одно твёрдое.
// seen: x – температура, y – количество газа (объём при одной атмосфере и 300 К, с учётом тепла), z – плотность в долях налитого, w – наполненность. Только считается, не хранится.

// Узлов на один больше, чем клеток: грани клетки лежат в узлах i и i+1.
fn node(c: vec3u) -> u32 { let m = world.cells + 1u; return c.x + m.x * (c.y + m.y * c.z); }
fn cellAt(i: u32) -> vec3u { let m = world.cells + 1u; return vec3u(i % m.x, (i / m.x) % m.y, i / (m.x * m.y)); }
fn stride() -> vec3u { let m = world.cells + 1u; return vec3u(1u, m.x, m.x * m.y); }
fn gassy(kind: f32) -> bool { return kind == AIR || kind == OUTSIDE; }
fn cellOf(x: vec3f) -> vec3u { return vec3u(clamp(x / world.size, vec3f(0), vec3f(world.cells) - 0.001)); }

// Место точки между узлами. axis 0..2 – сетка этой составляющей скорости, 3 – центры клеток.
struct Spot { base: vec3u, part: vec3f }
fn spot(x: vec3f, axis: u32) -> Spot {
  let g = x / world.size;
  let n = vec3f(world.cells);
  var a = clamp(g - 0.5, vec3f(0), n - 1.0001);
  if (axis < 3u) { a[axis] = clamp(g[axis], 0f, n[axis] - 0.0001); }
  let b = vec3u(a);
  return Spot(b, a - vec3f(b));
}
fn corner(k: u32) -> vec3u { return vec3u(k & 1u, (k >> 1u) & 1u, k >> 2u); }
fn share(o: vec3u, f: vec3f) -> f32 { let w = mix(1 - f, f, vec3f(o)); return w.x * w.y * w.z; }
// Случай от нуля до единицы для числа v Им округляют малое, чтобы оно не терялось раз за разом в одну сторону.
fn chance(v: f32, seed: u32) -> f32 { return f32(shuffled(bitcast<u32>(v) ^ (seed * 2654435761u)) >> 16u) / 65536f; }
// Дробное целым так, чтобы в среднем сошлось: дробная часть – вероятность округлить вверх.
fn evened(v: f32, seed: u32) -> i32 { return i32(floor(v + chance(v, seed))); }
