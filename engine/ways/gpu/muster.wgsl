// Сколько пачек нужно, чтобы обойти только те частицы, что касаются чужих кусков. Обычно их сотни из тысяч, а кругов много.
@group(0) @binding(2) var<storage, read_write> work: array<u32>;
@group(0) @binding(5) var<storage, read_write> touch: array<atomic<i32>>;
const PACK = 64u; const PLACE = 6u; // первые шесть чисел – пачки давления, см. reset
@compute @workgroup_size(1) fn main() { let m = world.cells + 1u; work[PLACE] = (u32(atomicLoad(&touch[m.x * m.y * m.z * 2u])) + PACK - 1u) / PACK; work[PLACE + 1u] = 1u; work[PLACE + 2u] = 1u; }
