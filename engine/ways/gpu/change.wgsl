// Обмен теплом и превращение жидкость – пар решаются вместе: сколько испарилось, столько тепла и ушло.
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
  // В пузыри. Новый рождается у стенки при перегреве 5 К, в толще – 15 К: там нет готовых ямок с газом.
  let p = absolute(press[i]); let ts = boiling(p); let over = t - ts;
  let toGas = unit * GAS * ROOM / (world.molar * ATMOSPHERE * s * s * s); // частица жидкости -> количество газа
  var area = 6 * min(room[i].z, 0.7) / BUBBLE * s * s * s;
  // Тонкий слой у горячей стенки перегрет сильнее всей клетки. Чем сильнее, тем больше тепла уходит прямо в пар.
  let gift = stove * s * s * dt / unit; heat += gift;
  let skin = over + stove / film(); // перегрев этого слоя
  if (stove > 0) { lost += gift / l * clamp((skin - 5) / 10, 0f, 1f); }
  if ((wall && over > 5) || over > 15) { area += 0.2 * s * s; }
  if (over > 0) { lost += min(area * film() * over * dt / l / unit, 0.5 * m * world.heatLiquid * over / l); }
  else if (gas[i].y > 0) {
    // В холодной жидкости пузырь гаснет, остаётся столько пара, сколько удержит чужой газ в нём.
    let r = min(vapour(t) / max(p, 1f), 0.98); let extra = gas[i].y - gas[i].x * r / (1 - r);
    if (extra > 0) { lost -= min(area * film() * -over * dt / l / unit, extra / toGas); }
  }
  lost = clamp(lost, -0.2 * m, 0.3 * m);
  gas[i].y = max(gas[i].y + lost * toGas, 0f);
  if (who == NONE) { room[i].y = (gas[i].x + gas[i].y) * t / ROOM; } else { room[i].y += lost * toGas * t / ROOM; }
  keep(i, GAIN, (heat - lost * l) / (m - lost)); keep(i, LOSS, lost / m);
}
