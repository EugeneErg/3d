// Тепло между клетками и испарение с поверхности: сколько испарилось, столько тепла и ушло. Пузыри – в grow.
// Холодная стенка: пар оседает росой, роса может и высохнуть. Тепло уходит в стенку.
fn dew(c: vec3u, i: u32, unit: f32, toGas: f32) {
  if (world.chill <= 0 || label(i) <= 0) { return; }
  var faces = 0f;
  for (var k = 0u; k < 6u; k++) { let j = beside(c, i, k); if (j == i || (before[j].w == SOLID && room[j].w == 0)) { faces += 1; } }
  let n = gas[i].x + gas[i].y;
  if (faces == 0 || n <= 0) { return; }
  var out = leaving(world.chill, absolute(press[i]), gas[i].y / n) * faces * world.size * world.size * world.dt / unit;
  out = clamp(out, -0.2 * gas[i].y / toGas, max(-room[i].z, 0f));
  let t = room[i].w;
  gas[i].y += out * toGas; room[i].y = max(room[i].y + out * toGas * t / ROOM, 0f); room[i].z = min(room[i].z + out, 0f);
}
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); let me = before[i].w;
  let s = world.size; let dt = world.dt;
  let unit = world.density * s * s * s / world.rest; // килограммов в целой частице
  let toGas = unit * GAS * ROOM / (world.molar * ATMOSPHERE * s * s * s); // частица жидкости -> количество газа
  if (me == AIR) { dew(c, i, unit, toGas); return; }
  if (me != LIQUID) { return; }
  let m = sum(i, MASS);
  if (m < 0.01) { return; }
  let t = room[i].w;
  // Вода накрыла росу: капли вливаются в неё со своим теплом.
  if (room[i].z < 0) {
    let drops = -room[i].z; room[i].z = 0;
    let own = world.fusion + (world.chill - world.melts) * world.heatLiquid; let mine = sum(i, HEAT) * 8 * 1000 / m;
    atomicAdd(&pile[i * 24u + 17u], -i32(round(drops * 16777216f)));
    atomicAdd(&pile[i * 24u + 18u], i32(round(drops * (mine - own) / 1000 * 65536f)));
  }
  let l = latent(t); let who = owner(c, i);
  var heat = 0f; var stove = 0f; var lost = 0f; var wall = false; var open = false; var face = 0u;
  for (var k = 0u; k < 6u; k++) {
    let j = beside(c, i, k);
    if (j == i) { wall = true; continue; }
    let kind = before[j].w;
    if (kind == LIQUID) { heat += world.conducts * s * (room[j].w - t) * dt / unit; }
    if (kind == SOLID) { wall = true; if (room[j].x == 1) { stove += room[j].w; } } // у стенки здесь мощность, Вт/м²
    if (gassy(kind) && !open) { open = true; face = j; }
  }
  // С поверхности.
  if (open) {
    let p = absolute(press[face]); let n = gas[face].x + gas[face].y;
    var out = leaving(t, p, gas[face].y / max(n, 0.000001)) * s * s * dt / unit;
    if (out > 0) { out = min(out, 0.5 * m * world.heatLiquid * max(t - boiling(p), 2f) / l); }
    // Осесть может только тот пар, что лежит в этой же клетке: иначе вода прибавилась бы, а пар не убавился.
    lost += max(out, -0.9 * gas[i].y / toGas);
  }
  heat += stove * s * s * dt / unit;
  lost = clamp(lost, -min(0.2 * m, 0.9 * gas[i].y / toGas), 0.3 * m);
  gas[i].y = max(gas[i].y + lost * toGas, 0f);
  if (who == NONE) { room[i].y = (gas[i].x + gas[i].y) * t / ROOM; } else { room[i].y += lost * toGas * t / ROOM; }
  keep(i, GAIN, (heat - lost * l) / (m - lost)); keep(i, LOSS, lost / m);
}
