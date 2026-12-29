// Мир твёрдых тел: полки, общие для всех программ. Запись тела – body/body.wgsl.
struct Pair { a: u32, b: u32, many: u32, spare: u32 }
struct Pairs { many: atomic<u32>, spare: array<u32, 3>, list: array<Pair> }
// Касание: way толкает первое тело прочь от второго. Место – точка на каждом теле в его осях, без учёта round; load и hold – накопленные толчки, Н·с.
struct Touch { way: vec3f, gap: f32, one: vec3f, load: f32, two: vec3f, rubs: f32, hold: vec3f, on: f32 }
struct Yard { pull: vec3f, dt: f32, bodies: u32, ahead: f32, room: u32, tug: f32, pulls: array<vec4f, 2> } // ahead – на сколько секунд вперёд ищем касания; tug – сильнее ускорения здесь не бывает; pulls – что притягивает: место и сила
@group(0) @binding(0) var<uniform> yard: Yard;
@group(0) @binding(1) var<storage, read_write> body: array<Body>;
@group(0) @binding(2) var<storage, read> shape: array<vec4f>;
@group(0) @binding(3) var<storage, read> links: array<u32>;
@group(0) @binding(4) var<storage, read_write> pairs: Pairs;
@group(0) @binding(5) var<storage, read_write> past: Pairs;
@group(0) @binding(6) var<storage, read_write> touch: array<Touch>;
@group(0) @binding(7) var<storage, read_write> touched: array<Touch>;
@group(0) @binding(8) var<storage, read_write> jolt: array<atomic<i32>>; // на тело: прибавка скорости, вращения и сколько касаний; после всех – самое быстрое, мм/с
const CLOSE = 0.05; const EVEN = 0.01; // просвет, при котором тела считаем соседями, и насколько ребро должно быть лучше грани – в размерах меньшего тела
const JOLT = 7u; const EACH = 4u; // касаний у пары не больше
const SPEEDS = 1048576f; const SPINS = 262144f; // дробность прибавок: до 2 км/с и 8 тысяч рад/с
// Как раскрутится тело от толчка с моментом l.
fn eased(b: Body, l: vec3f) -> vec3f { let m = back(b.turn, l); return turned(b.turn, vec3f(b.ease.x * m.x + b.skew.x * m.y + b.skew.y * m.z, b.skew.x * m.x + b.ease.y * m.y + b.skew.z * m.z, b.skew.y * m.x + b.skew.z * m.y + b.ease.z * m.z)); }
fn many() -> u32 { return min(atomicLoad(&pairs.many), yard.room); }
