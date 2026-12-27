// Суммы объёма и мера его газа.
fn wholeOf(r: u32) -> Mix {
  var m: Mix; let u = f32(COARSE);
  for (var k = 0u; k < world.kinds; k++) { m.kg[k] = f32(atomicLoad(&pile[r * 24u + SUMS + k])) * kgUnit() * u; }
  m.heat = f32(atomicLoad(&pile[r * 24u + SUMS + HEAT])) * world.joule * u;
  return m;
}
// Сколько места занял бы этот газ при одной атмосфере, в клетках. С учётом тепла.
fn amountOf(m: ptr<function, Mix>, t: f32) -> f32 { return molesOf(m) * MOLAR_GAS * t / (ATMOSPHERE * world.size * world.size * world.size); }
