// Записи, общие для всех программ замера. Смещения считаем от формы покоя: у обычных чисел видеокарты семь знаков, а гранит лопается при удлинении в одну пятитысячную.
struct World { dt: f32, young: f32, shear: f32, bulk: f32, tears: f32, cracks: f32, rubs: f32, full: f32, yields: f32, hardens: f32, power: f32, draws: f32, ball: f32, heavy: f32, spare: vec2f }
struct Part { rest: array<vec4f, 3> }                                   // обратная форма покоя; w первой строки – объём, м³
struct Stress { flat: vec4f, side: vec4f }                              // xx, yy, zz, утекло; xy, xz, yz, держат ли её соседи
struct Border { one: u32, two: u32, ends: vec2u, nodes: vec3u, holds: f32, along: vec3f, area: f32, across: vec3f, wide: f32, out: vec3f } // ends – углы той и другой стороны, по два бита
struct Crack { first: vec3f, holds: f32, pull: vec3f, most: f32, state: u32, a: u32, b: u32, c: u32 } // pull – сила на каждый из трёх углов первой части, Н
const WHOLE = 0u; const OPENS = 1u; const GONE = 2u; const PARTED = 3u;
@group(0) @binding(0) var<uniform> world: World;
