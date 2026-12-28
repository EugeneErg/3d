@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); let me = before[i].w;
  atomicStore(&pile[i * PILE + LABEL], select(NONE, select(0, i32(i) + 1, me == AIR), gassy(me)));
}
