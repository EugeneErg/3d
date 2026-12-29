// Излом. Формы здесь можно менять. fate – что ждёт тело: где порвётся и сколько в нём запасено.
struct Fate { plane: vec4f, long: vec2f, charge: f32, fresh: u32, spot: vec3f, spare: f32, across: vec3f, spare2: f32 } // плоскость разрыва в осях тела, докуда тело тянется по обе её стороны, м; Дж; 1 – ещё не разрезано; spot – откуда пошла трещина: где растянуто сильнее всего, across – вдоль какой линии там растянуто одинаково
@group(0) @binding(2) var<storage, read_write> shape: array<vec4f>;
@group(0) @binding(3) var<storage, read_write> links: array<u32>;
@group(0) @binding(10) var<storage, read_write> fate: array<Fate>;
@group(0) @binding(12) var<storage, read_write> suspect: array<u32>; // у кого считать прочность
fn take(b: Body) { whole.faces = min(b.planes.y, FACES); for (var f = 0u; f < whole.faces; f++) { whole.out[f] = shape[b.planes.x + f]; let r = b.rings + f * 2u; whole.size[f] = min(links[r + 1u], RING); for (var k = 0u; k < whole.size[f]; k++) { whole.ring[f][k] = shape[b.corners.x + links[links[r] + k]].xyz; } } }
