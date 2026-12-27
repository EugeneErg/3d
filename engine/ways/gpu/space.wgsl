// Клетка узнаёт, сколько места в ней заняли пузыри.
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c);
  if (before[i].w != LIQUID) { return; }
  let taken = min(f32(atomicLoad(&book[i * PAGE + SPACE])) / 65536f, 0.75);
  room[i].z = min(room[i].z + taken, 0.75); seen[i].z = min(seen[i].z + taken, 0.8);
}
