// Суммы трения по граням тела: складывают слои (tug), читает тело (haul). Каждая – двумя целыми, крупное и мелочь: мёд тянет в сто тысяч раз сильнее воды.
const REACH = 16f; // плечо меряем такими кусками, клеток: иначе суммы для вращения не влезли бы в целое
const BITS_ = 262144f; const MOST_ = 8000f; // дробность и предел одного слагаемого
// Суммы: связь по осям (3), недостача хода (3), недостача вращения (3), связь вращения: xx, yy, zz, xy, yz, zx.
fn add(r: u32, k: u32, v: f32) { let n = i32(round(clamp(v, -MOST_, MOST_) * BITS_)); let big = n >> 10u; atomicAdd(&clump[body(r, TIES + 2u * k)], big); atomicAdd(&clump[body(r, TIES + 2u * k + 1u)], n - (big << 10u)); }
fn summed(r: u32, k: u32) -> f32 { return (f32(atomicExchange(&clump[body(r, TIES + 2u * k)], 0)) * 1024 + f32(atomicExchange(&clump[body(r, TIES + 2u * k + 1u)], 0))) / BITS_; }
fn three(r: u32, k: u32) -> vec3f { return vec3f(summed(r, k), summed(r, k + 1u), summed(r, k + 2u)); }
