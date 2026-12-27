// Состояние газа. Количество меряем объёмом, который он занял бы при одной атмосфере и нынешней температуре.
const ATMOSPHERE = 101325f;
fn pressureOf(amount: f32, volume: f32) -> f32 { return amount / max(volume, 0.0001) * ATMOSPHERE; }
fn volumeOf(amount: f32, pressure: f32) -> f32 { return amount * ATMOSPHERE / max(pressure, 100f); }

// Решатель хранит давление в своих единицах, считая от наружного. Наружное может быть и нулём.
fn unitOf() -> f32 { return world.density * world.size / world.dt; }
fn absolute(q: f32) -> f32 { return max(world.outside * ATMOSPHERE + q * unitOf(), 0f); }
