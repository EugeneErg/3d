// Где есть твёрдые частицы. Прирастает только то, что застыло прямо у стенки; положенное на неё твёрдое – лежит.
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; if (p >= world.count || place[p].y < -500) { return; }
  var m = mixes[p]; if (!stands(&m)) { mixes[p].grown = 0; return; }
  let c = cellOf(place[p].xyz); let i = node(c); atomicAdd(&clump[slot(i, COUNT)], 1);
  if (m.grown == 0) { mixes[p].grown = 3 + select(1f, 2f, walls(c) > 0); } // три сверху – только что: грань ей даст face
}
