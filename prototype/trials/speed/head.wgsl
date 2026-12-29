// Записи, общие для всех программ замера. Смещения считаем от формы покоя: у обычных чисел видеокарты семь знаков, а гранит лопается при удлинении в одну пятитысячную.
// volume – сколько объёма части приходится на килограмм её угла, м³/кг.
struct World { dt: f32, young: f32, shear: f32, bulk: f32, tears: f32, cracks: f32, rubs: f32, full: f32, yields: f32, hardens: f32, power: f32, draws: f32, ball: f32, heavy: f32, volume: f32, spare: f32 }
struct Part { rest: array<vec4f, 3> }                                   // обратная форма покоя; w первой строки – объём, м³
struct Stress { flat: vec4f, side: vec4f }                              // xx, yy, zz, утекло; xy, xz, yz, держат ли её соседи
struct Border { one: u32, two: u32, ends: vec2u, nodes: vec3u, holds: f32, along: vec3f, area: f32, across: vec3f, wide: f32, out: vec3f } // ends – углы той и другой стороны, по два бита
struct Crack { first: vec3f, holds: f32, pull: vec3f, most: f32, state: u32, a: u32, b: u32, c: u32 } // pull – сила на каждый из трёх углов первой части, Н
const WHOLE = 0u; const OPENS = 1u; const GONE = 2u; const PARTED = 3u;
fn outer(a: vec3f, b: vec3f) -> mat3x3f { return mat3x3f(a * b.x, a * b.y, a * b.z); }
// Прирост объёма по h – насколько растяжение отличается от покоя. Без единицы: иначе у малых сдвигов не останется знаков.
fn growthOf(h: mat3x3f) -> f32 { return h[0].x + h[1].y + h[2].z + (h[0].x * h[1].y - h[0].y * h[1].x) + (h[0].x * h[2].z - h[0].z * h[2].x) + (h[1].y * h[2].z - h[1].z * h[2].y) + determinant(h); }
@group(0) @binding(0) var<uniform> world: World;
