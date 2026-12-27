// Общее для тех, кто ведёт газ.
// Чья это поверхность: клетка воздуха над жидкостью. Если воздуха рядом нет – сама клетка.
fn host(c: vec3u, i: u32) -> u32 {
  for (var k = 0u; k < 6u; k++) { let j = beside(c, i, k); if (j != i && gassy(before[j].w)) { return j; } }
  return i;
}
// Сколько места занял бы этот газ при одной атмосфере, в клетках. С учётом тепла.
fn amountOf(m: ptr<function, Mix>, t: f32) -> f32 { return molesOf(m) * MOLAR_GAS * t / (ATMOSPHERE * world.size * world.size * world.size); }
// Щель под неплотной крышкой идёт по её краю: клетка, у которой стенка и сверху, и сбоку.
fn leaky(c: vec3u) -> bool {
  if (world.gap == 0) { return false; }
  let i = node(c);
  if (room[i + stride().y].x != 1) { return false; }
  for (var k = 0u; k < 6u; k++) { if (k % 3u != 1u) { let j = beside(c, i, k); if (j != i && room[j].x == 1) { return true; } } }
  return false;
}
// Капли тумана вливаются в плотное или садятся плёнкой. Их тепло до сих пор считалось вместе с теплом воздуха.
fn soak(i: u32, j: u32) -> f32 {
  let kg = max(cells[i].grain.kg[MAIN], 0f); let got = carry(i, GRAIN, j, DENSE, MAIN, kg);
  var m = cells[i].body; return carry(i, BODY, j, DENSE, HEAT, got * denseHeat(MAIN, gasWarmth(&m, cells[i].grain.kg[MAIN])));
}
