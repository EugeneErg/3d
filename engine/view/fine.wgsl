// Поверхность тонкой жидкости – струй, капель, плёнок, которых сетка физики не видит, – по частицам, вдвое мельче клеток физики. Физику только читает.
struct Field { cells: vec3u, size: f32, dust: f32, density: f32, count: u32, fine: u32 }
@group(0) @binding(0) var<uniform> field: Field;
@group(0) @binding(1) var<storage, read_write> heap: array<atomic<i32>>; // на узел: насколько он внутри
// На клетку: есть ли здесь такая поверхность (единица – сейчас, двойка – кадром раньше); сколько в ней таких частиц, сумма мест (3) и их произведений (6).
@group(0) @binding(2) var<storage, read_write> near: array<atomic<i32>>;
const ONE = 4096f;
fn many() -> vec3u { return field.cells * field.fine; }
fn spot(c: vec3u) -> u32 { let n = many(); return c.x + n.x * (c.y + n.y * c.z); }
fn yard(c: vec3u) -> u32 { return (c.x + field.cells.x * (c.y + field.cells.y * c.z)) * YARD; }
const OFFSET = 8f; // сдвиг расстояния до тонкой жидкости: ноль в накопителе занят, он значит, что здесь ничего нет
