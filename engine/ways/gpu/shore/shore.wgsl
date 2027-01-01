// Берег: где вода встречает тела. Вода видит тело как набор точек, каждая отвечает за свой кусочек объёма. Точки стоят в осях тела и едут с ним,
// поэтому объём, который тело вытесняет, не зависит от того, как оно легло на сетку. Тела и точки даёт процессор (cpu/soak.hpp).
struct Hulk {
  at: vec3f, light: f32,      // середина масс, м; light – обращённая масса, 1/кг
  turn: vec4f,
  speed: vec3f, bulk: f32,    // объём, м³
  spin: vec3f, first: u32,    // с какой записи начинаются его выпуклые части (blocks) и сколько их
  ease: vec3f, many: u32,     // обращённый момент инерции в осях тела: xx, yy, zz
  skew: vec3f, spare0: f32,   // xy, xz, yz
  drive: vec3f, spare1: f32,  // чем его ускоряет всё, кроме воды: тяжесть, опоры, удары, м/с²
  whirl: vec3f, spare2: f32,  // и раскручивает
  goal: vec3f, spare3: f32,   // где оно будет к концу кадра: в этом месте нарисованы его части
  aim: vec4f,
  water: vec3f, spare4: f32,  // сколько скорости и вращения дала вода с начала кадра: это читает процессор
  swirl: vec3f, spare5: f32,
}
struct Point { at: vec3f, bulk: f32, who: u32 } // место в осях тела, м; объём, м³; номер тела
struct Points { many: u32, hulks: u32, spare: vec2u, list: array<Point> }
@group(0) @binding(1) var<storage, read_write> hulks: array<Hulk>;
@group(0) @binding(7) var<storage, read_write> points: Points;
fn grainBulk() -> f32 { return world.size * world.size * world.size / world.rest; } // объём частицы, м³
fn densityOf(h: Hulk) -> f32 { return 1 / (h.light * h.bulk * world.density); } // в долях налитого
fn led(q: vec4f, by: vec3f) -> vec4f { let h = by / 2; return normalize(q + vec4f(h * q.w + cross(h, q.xyz), -dot(h, q.xyz))); } // поворот, доведённый на малый угол
// Тело, каким его видит вода в этом шаге: на полпути до следующего места. Сила в середине пути, а не в начале, – и качка на воде сама собой не нарастает и не гаснет (шаг Верле, 1967).
fn halfway(i: u32) -> Hulk { var h = hulks[i]; let t = world.dt / 2; h.at += h.speed * t; h.turn = led(h.turn, h.spin * t); return h; }
// Точка p в мире; bulk – сколько она вытесняет, частиц.
struct Mark { x: vec3f, bulk: f32, r: u32, inside: bool }
fn markOf(p: u32) -> Mark {
  let q = points.list[p]; let h = halfway(q.who); let x = h.at + turned(h.turn, q.at); let top = vec3f(world.cells) * world.size;
  return Mark(x, q.bulk / grainBulk(), q.who, all(x > vec3f(0)) && all(x < top));
}
