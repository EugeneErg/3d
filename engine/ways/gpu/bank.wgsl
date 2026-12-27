// Клетка: сколько места заняли пузыри и что они отдали, лопнув.
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); let me = before[i].w;
  let own = f32(atomicLoad(&pile[i * 24u + 19u])) / 8192f; let steam = f32(atomicLoad(&pile[i * 24u + 20u])) / 8192f;
  if (own + steam > 0) { gas[i].x += own; gas[i].y += steam; room[i].y += (own + steam) * room[i].w / ROOM; }
  if (me != LIQUID) { return; }
  let held = min(f32(atomicLoad(&pile[i * 24u + 16u])) / 65536f, 0.75);
  room[i].z = min(room[i].z + held, 0.75); gas[i].z = min(gas[i].z + held, 0.8);
}
