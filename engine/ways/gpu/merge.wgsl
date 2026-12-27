@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let n = id.x;
  if (n < world.sites || n >= MANY) { return; }
  let b = bubbles[n]; let j = u32(atomicLoad(&tray[8u + n * 8u + 7u]));
  if (b.alive == 0 || j == n || u32(atomicLoad(&tray[8u + j * 8u + 7u])) != j) { return; }
  // Количество – в кубических микрометрах тысячами: целые складываются точно.
  let q = b.own + b.vapour; let k = 8u + j * 8u;
  atomicAdd(&tray[k], i32(b.own * 1e12)); atomicAdd(&tray[k + 1u], i32(b.vapour * 1e12));
  for (var a = 0u; a < 3u; a++) { atomicAdd(&tray[k + 2u + a], i32((b.at[a] - bubbles[j].at[a]) * q * 1e13)); }
  bubbles[n].alive = 0;
}
