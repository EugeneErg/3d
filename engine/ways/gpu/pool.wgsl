// Быстрый путь: газ всюду одинаков и ничто его не греет. Тогда ветер ничего в нём не меняет, и достаточно поделить его поровну.
const SUMS = 8u; const WIDE = 512f; // крупнее, чем в книге: сумма по всему объёму
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c);
  if (before[i].w == SOLID) { return; }
  let who = owner(c, i);
  if (who <= 0) { return; }
  let r = u32(who - 1) * 24u + SUMS;
  for (var k = 0u; k < world.kinds; k++) { atomicAdd(&pile[r + k], fair(cells[i].body.kg[k] / kgUnit() / WIDE, i + k)); }
  atomicAdd(&pile[r + HEAT], fair(cells[i].body.heat / world.joule / WIDE, i));
}
