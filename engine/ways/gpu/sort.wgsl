// Где есть твёрдые частицы и чьи. Прирастает только то, что застыло прямо у стенки; положенное на неё твёрдое – лежит.
// Места в клетке раздаются по старшинству: первое – куску с самым большим ключом, второе – следующему за ним. Круг на место: так ответ не зависит от того, кто успел раньше.
// Четвёртому куску в клетке места нет – его частицы подождут до следующего шага.
override task = 0; // 0, 1, 2 – чьё это место; 3 – сколько здесь частиц у каждого
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; if (p >= world.count || left_(place[p])) { return; } let c = cellOf(place[p].xyz); let i = node(c); let mine = key(p);
  if (task == 0) {
    var m = mixes[p]; if (!stands(&m)) { mixes[p].grown = 0; mixes[p].apart = 0; return; }
    if (m.grown == 0) { mixes[p].grown = 3 + select(1f, 2f, walls(c) > 0); } // три сверху – только что: грань ей даст face
    atomicMax(&clump[slot(i, KEY)], mine); return;
  }
  if (mixes[p].grown == 0) { return; }
  if (task < i32(SEATS)) { let s = u32(task); if (mine < atomicLoad(&clump[slot(i, (s - 1u) * SEAT + KEY)])) { atomicMax(&clump[slot(i, s * SEAT + KEY)], mine); } return; }
  atomicAdd(&clump[slot(i, COUNT)], 1); let s = seat(i, mine); if (s < SEATS) { atomicAdd(&clump[slot(i, s * SEAT + BULK_)], i32(STAMP)); }
}
