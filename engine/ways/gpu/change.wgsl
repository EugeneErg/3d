// Тепло между клетками и испарение с поверхности: сколько испарилось, столько тепла и ушло. Пузыри – в grow.
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); let me = before[i].w;
  if (me != LIQUID) { return; }
  let m = sum(i, MASS);
  if (m < 0.01) { return; }
  let t = room[i].w; let s = world.size; let dt = world.dt;
  let unit = world.density * s * s * s / world.rest; // килограммов в целой частице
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
    lost += max(out, -gas[face].y * 0.05);
  }
  heat += stove * s * s * dt / unit;
  let toGas = unit * GAS * ROOM / (world.molar * ATMOSPHERE * s * s * s); // частица жидкости -> количество газа
  lost = clamp(lost, -0.2 * m, 0.3 * m);
  gas[i].y = max(gas[i].y + lost * toGas, 0f);
  if (who == NONE) { room[i].y = (gas[i].x + gas[i].y) * t / ROOM; } else { room[i].y += lost * toGas * t / ROOM; }
  keep(i, GAIN, (heat - lost * l) / (m - lost)); keep(i, LOSS, lost / m);
}
