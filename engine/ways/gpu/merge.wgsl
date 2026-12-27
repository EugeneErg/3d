@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let n = id.x;
  if (n >= MANY) { return; }
  let b = bubbles[n]; let j = u32(atomicLoad(&tray[16u + n * 16u + 15u]));
  if (b.alive == 0 || j == n || u32(atomicLoad(&tray[16u + j * 16u + 15u])) != j) { return; }
  // Смесь переходит целыми числами книги, место – с весом по количеству газа.
  let q = 16u + j * 16u;
  for (var k = 0u; k < world.kinds; k++) { atomicAdd(&tray[q + k], i32(round(b.gas.kg[k] / kgUnit()))); }
  atomicAdd(&tray[q + HEAT], i32(round(b.gas.heat / world.joule)));
  atomicAdd(&tray[q + 9u], i32(b.amount * 1e12));
  for (var a = 0u; a < 3u; a++) { atomicAdd(&tray[q + 10u + a], i32((b.at[a] - bubbles[j].at[a]) * b.amount * 1e13)); }
  bubbles[n].alive = 0;
}
