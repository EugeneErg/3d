// Где есть твёрдые частицы и чьи. Прирастает только то, что застыло прямо у стенки; положенное на неё твёрдое – лежит.
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; if (p >= world.count || place[p].y < -500) { return; }
  var m = mixes[p]; if (!stands(&m)) { mixes[p].grown = 0; mixes[p].apart = 0; return; }
  let c = cellOf(place[p].xyz); let i = node(c); atomicAdd(&clump[slot(i, COUNT)], 1);
  // Своё место в клетке: где сидит мой кусок или первое свободное. Четвёртому куску в клетке места нет – его частицы подождут до следующего шага.
  let mine = key(p);
  for (var s = 0u; s < SEATS; s++) {
    let k = slot(i, s * SEAT + KEY); var was = atomicLoad(&clump[k]);
    for (var n = 0; n < 8 && was == 0; n++) { let got = atomicCompareExchangeWeak(&clump[k], 0, mine); was = select(got.old_value, mine, got.exchanged); }
    if (was == mine) { atomicAdd(&clump[slot(i, s * SEAT + MANY_)], 1); break; }
  }
  if (m.grown == 0) { mixes[p].grown = 3 + select(1f, 2f, walls(c) > 0); } // три сверху – только что: грань ей даст face
}
