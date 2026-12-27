// Где есть твёрдые частицы.
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; if (p >= world.count || place[p].y < -500) { return; }
  var m = mixes[p]; if (stands(&m)) { atomicAdd(&clump[slot(node(cellOf(place[p].xyz)), COUNT)], 1); }
}
