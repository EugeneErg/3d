// Крупинки своего размера – дым, мука, песок – падают сквозь воздух, каждое вещество со своей скоростью. Долетели до пола или стенки – ложатся на неё слоем, до жидкости – тонут в ней.
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(7) var<storage, read_write> lift: array<vec4f>;
override parts = 1f;
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; } let i = node(c); if (before[i].w != AIR) { return; } var m = cells[i].body; var g = cells[i].grain; let way = pull((vec3f(c) + 0.5) * world.size); let down = length(way); if (down <= 0) { return; }
  let t = gasWarmth(&m, &g); let thin = max(thins(&m, t), 1e-6); let air = max(lift[i].y, 0.05);
  for (var k = 0u; k < world.kinds; k++) {
    let w = world.kind[k]; let all = g.kg[k]; if (w.speck <= 0 || all <= 0) { continue; }
    var goes = abs(way) / down * falls(w.speck, w.grit, air, thin, down) * world.lapse / parts / world.size; goes /= max(goes.x + goes.y + goes.z, 1f);
    for (var a = 0u; a < 3u; a++) {
      let up = way[a] > 0; if (goes[a] <= 0 || (!up && c[a] == 0u) || (up && c[a] + 1u >= world.cells[a])) { continue; } let j = select(i - stride()[a], i + stride()[a], up); let kg = all * goes[a];
      if (gassy(before[j].w)) { let q = carry(i, GRAIN, j, GRAIN, k, kg); carry(i, BODY, j, BODY, HEAT, q * denseHeat(k, t)); continue; }
      let wet = before[j].w == LIQUID; let to = select(i, j, wet); let home = select(FILM, DENSE, wet); let q = carry(i, GRAIN, to, home, k, kg); carry(i, BODY, to, home, HEAT, q * denseHeat(k, t));
    }
  }
}
