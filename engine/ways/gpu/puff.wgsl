// Источники в воздухе: в этом месте воздух движется с такой скоростью, такой он теплоты, и столько в нём прибывает вещества. Берётся всё снаружи, и книга это помнит. Рука ведёт воздух так же: он слишком лёгок, чтобы ей мешать.
@group(0) @binding(4) var<storage, read_write> wind: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
fn inside_(x: vec3f, at: vec4f) -> f32 { let q = distance(x, at.xyz) / at.w; return max(1 - q * q, 0f); }
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; } let i = node(c);
  for (var a = 0u; a < 3u; a++) {
    if (c[a] == 0u) { continue; } let j = i - stride()[a]; if (!gassy(before[i].w) || !gassy(before[j].w)) { continue; }
    var x = (vec3f(c) + 0.5) * world.size; x[a] -= 0.5 * world.size; var v = wind[i][a];
    for (var k = 0u; k < u32(world.puffs[0].what.w); k++) { let p = world.puffs[k]; v = mix(v, p.speed[a], min(2 * inside_(x, p.at), 1f)); }
    if (world.handRadius > 0) { v = mix(v, world.handSpeed[a], min(2 * inside_(x, vec4f(world.hand.xyz, world.handRadius)), 1f)); } wind[i][a] = v;
  }
  if (any(c >= world.cells) || before[i].w != AIR) { return; }
  for (var n = 0u; n < u32(world.puffs[0].what.w); n++) {
    let p = world.puffs[n]; let s = inside_((vec3f(c) + 0.5) * world.size, p.at); if (s <= 0) { continue; } let k = u32(p.what.x); let t = p.speed.w; let kg = p.what.y * world.lapse * s * p.what.z;
    var m = cells[i].body; var g = cells[i].grain; var c_ = 0f; for (var q = 0u; q < world.kinds; q++) { c_ += max(m.kg[q], 0f) * world.kind[q].heatGas; }
    // Воздух в этом месте сменяется струёй: какая доля за шаг.
    var heat = min(length(p.speed.xyz) * world.lapse / p.at.w, 1f) * s * c_ * (t - gasWarmth(&m, &g));
    if (kg > 0) { let flies = world.kind[k].speck > 0; leave(i, select(BODY, GRAIN, flies), k, -kg); heat += kg * select(gasHeat(k, t), denseHeat(k, t), flies); }
    leave(i, BODY, HEAT, -heat);
  }
}
