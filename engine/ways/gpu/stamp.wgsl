// Частицы куска отмечают на гранях сетки, сколько там занято.
@group(0) @binding(6) var<storage, read_write> mixes: array<Mix>;
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; if (p >= world.count || left_(place[p]) || mixes[p].apart <= 0) { return; }
  tread(place[p].xyz, mixes[p].part, i32(mixes[p].apart));
}
