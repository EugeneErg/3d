// Между делом: начать поиск заново и сказать, сколько программам работать.
override task = 0u; // 0 – новый поиск, 1 – что-то раскололось, ищем ещё раз, 2 и 3 – сколько вышло пар в первый и во второй раз, 4 – у скольких считать прочность, 5 – ломать ли
@group(0) @binding(11) var<storage, read_write> works: array<u32, 16>; // пачек, 1, 1, 0: толчки, касания, прочность, излом
fn work(k: u32, packs: u32) { works[k * 4u] = packs; works[k * 4u + 1u] = 1u; works[k * 4u + 2u] = 1u; }
@compute @workgroup_size(1) fn main() {
  let broke = atomicLoad(&crowd.broke) > 0;
  if (task == 0) { atomicStore(&crowd.broke, 0u); atomicStore(&crowd.suspects, 0u); atomicStore(&crowd.due, 0u); atomicStore(&pairs.many, 0u); }
  if (task == 1 && broke) { atomicStore(&pairs.many, 0u); }
  if (task == 2 || task == 3) { let n = many(); work(0u, (n * EACH + 63u) / 64u); work(1u, select((n + 15u) / 16u, 0u, task == 3 && !broke)); }
  if (task == 4) { work(2u, (atomicLoad(&crowd.suspects) + 3u) / 4u); }
  if (task == 5) { work(3u, select(0u, (crowd.room + 3u) / 4u, atomicLoad(&crowd.due) > 0)); }
}
