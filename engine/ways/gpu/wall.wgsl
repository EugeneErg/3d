// Проводимость твёрдой клетки: смесь по массам.
fn conductsOf(i: u32) -> f32 {
  var s = 0f; var n = 0f;
  for (var k = 0u; k < world.kinds; k++) { let m = cells[i].body.kg[k]; s += m * world.kind[k].conductsSolid; n += m; }
  return max(s / max(n, 1e-20), 0.0001);
}
// Какую долю теплового света поглощает стенка.
fn emitsAt(i: u32) -> f32 { var m = cells[i].body; return blend(&m, seen[i].x).emits; }
// Стенка: плита греет её, комната остужает, соседние части делятся теплом.
fn wall(c: vec3u, i: u32) {
  let s = world.size; let mine = conductsOf(i); let thick = room[i].w;
  if (room[i].y > 0) { leave(i, BODY, HEAT, -room[i].y * s * s * world.warming); }
  for (var k = 0u; k < 6u; k++) {
    let j = beside(c, i, k); let border = j == i || (k > 2u && c[k - 3u] + 1u >= world.cells[k - 3u]);
    // Снаружи воздух комнаты и излучение вместе: около 10 Вт/(м²·К), из опыта. В пустоте этого нет.
    if (border) { leave(i, BODY, HEAT, select(0f, 10f, world.outside > 0) * (seen[i].x - world.outsideWarmth) * s * s * world.warming); }
    else if (k > 2u && solid(j)) {
      // Вдоль стенки тепло идёт сквозь её толщину, а не сквозь всю клетку.
      let w = 2 / (1 / (mine * thick) + 1 / (conductsOf(j) * room[j].w));
      heatOver(i, BODY, j, BODY, w * (seen[i].x - seen[j].x) * world.warming);
    }
  }
}
