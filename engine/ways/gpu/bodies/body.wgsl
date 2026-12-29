// Мир твёрдых тел: полки, общие для всех программ. Запись тела – body/body.wgsl.
struct Pair { a: u32, b: u32, many: u32, blow: f32, lasts: f32, spare: array<u32, 3> } // blow – с какой силой они вот-вот столкнутся, Н, ноль – не удар; lasts – сколько он продлится, с
struct Pairs { many: atomic<u32>, spare: array<u32, 3>, list: array<Pair> }
// Касание: way толкает первое тело прочь от второго. Место – точка на каждом теле в его осях, без учёта round; load и hold – накопленные толчки, Н·с. back – с какой скоростью после удара разойдутся, м/с. press – с какой силой давит в среднем за последний кадр, Н: на этой силе держится прочность, один шаг решателя слишком рваный.
struct Touch { way: vec3f, gap: f32, one: vec3f, load: f32, two: vec3f, rubs: f32, hold: vec3f, back: f32, press: vec4f }
struct Yard { pull: vec3f, dt: f32, crumb: f32, ahead: f32, room: u32, tug: f32, pulls: array<vec4f, 2>, cores: vec4f } // crumb – мельче этого осколок не отделяем, м³; room – для скольких пар есть место; ahead – на сколько секунд вперёд ищем касания; tug – сильнее ускорения здесь не бывает; pulls – что притягивает: место и сила, cores – радиусы этих шаров
@group(0) @binding(0) var<uniform> yard: Yard;
@group(0) @binding(1) var<storage, read_write> body: array<Body>;
@group(0) @binding(4) var<storage, read_write> pairs: Pairs;
@group(0) @binding(6) var<storage, read_write> touch: array<Touch>;
@group(0) @binding(8) var<storage, read_write> crowd: Crowd;
// Вещество, две строки на каждое: E/(1 – ν²), прочность на разрыв, твёрдость, работа трещины; E, плотность, показатель усталости.
@group(0) @binding(9) var<uniform> stuff: array<vec4f, 2 * KINDS>;
const CLOSE = 0.05; const EVEN = 0.01; // просвет, при котором тела считаем соседями, и насколько ребро должно быть лучше грани – в размерах меньшего тела
const SPEEDS = 1048576f; const SPINS = 262144f; // дробность прибавок: до 2 км/с и 8 тысяч рад/с
// Как раскрутится тело от толчка с моментом l.
fn eased(b: Body, l: vec3f) -> vec3f { let m = back(b.turn, l); return turned(b.turn, vec3f(b.ease.x * m.x + b.skew.x * m.y + b.skew.y * m.z, b.skew.x * m.x + b.ease.y * m.y + b.skew.z * m.z, b.skew.y * m.x + b.skew.z * m.y + b.ease.z * m.z)); }
// Следующее занятое место после j; last – за последним.
fn after(j: u32) -> u32 { return select(j + 1u, crowd.seats, j + 1u == crowd.guests); }
fn last() -> u32 { return crowd.seats + min(atomicLoad(&crowd.shards), crowd.room - crowd.seats); }
// Насколько далеко тело может оказаться за время ahead вместе с вращением.
fn goes(b: Body) -> f32 { return (length(b.speed) + length(b.spin) * b.reach + yard.tug * yard.ahead) * yard.ahead; }
// Насколько близкими считаем двоих: на сколько они могут сблизиться и ещё малость. С неподвижным – ровно столько, сколько телу позволено проехать.
fn nearby(a: Body, b: Body) -> f32 { return (length(a.speed - b.speed) + length(a.spin) * a.reach + length(b.spin) * b.reach + yard.tug * yard.ahead) * yard.ahead + CLOSE * min(a.reach, b.reach); }
fn many() -> u32 { return min(atomicLoad(&pairs.many), yard.room); }
const PI = 3.14159265;
