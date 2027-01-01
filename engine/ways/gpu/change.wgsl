// Обмен между соседями и превращение. Кто с кем встретился – в своих файлах: газ со стенкой (dew), газ с твёрдым (airs), стенка со стенкой (wall),
// плотное с плотным и стенкой (touches), кипение внутри (boil), испарение с поверхности (dry). Пишет только в книгу.
fn solid(j: u32) -> bool { return before[j].w == SOLID && room[j].x == 1; }
fn heatOver(i: u32, a: u32, j: u32, b: u32, q: f32) { carry(i, a, j, b, HEAT, q); }
// Плотное одной страницы книги: что это, какое оно и на что способно.
struct Lump { at: u32, stands: bool, mix: Mix, t: f32, has: Blend, heat: f32 }
fn lump(i: u32, stands_: bool) -> Lump {
  var l: Lump; l.at = page(i, stands_); l.stands = stands_; l.t = told(l.at, WARMTH); var m = poured(l.at); l.mix = m; l.has = blend(&m, l.t); l.heat = massOf(&m) * l.has.heat; return l;
}
// Доли молекул в том, что в нём течёт.
fn brew(l: Lump) -> array<f32, 8> { var m = l.mix; return solution(&m, l.t); }
fn there(i: u32, stands_: bool) -> bool { if (stands_ && world.homes.x < 2u) { return false; } return told(page(i, stands_), FILLS) > 0; }
// Какую долю грани закрывает текучее. Полная клетка – всю; капли и тонкий слой – сколько закрыли бы его частицы, лёжа рядом.
fn covers(i: u32) -> f32 { return select(min(told(page(i, false), FILLS) * pow(world.rest, 1f / 3), 1f), 1f, before[i].w == LIQUID); }
fn weighs(c: vec3u) -> f32 { return length(pull((vec3f(c) + 0.5) * world.size)); }
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c);
  if (solid(i)) { wall(c, i); return; }
  if (before[i].w == AIR) { dew(c, i); }
  touches(c, i); airs(c, i); let flows = there(i, false);
  // Капли и тонкий слой сохнут в газ своей же клетки. Кипеть им негде: пузырю в них не вырасти, перегретая просто сохнет быстрее.
  if (before[i].w == AIR && flows) { var me = lump(i, false); var x = brew(me); dry(i, i, covers(i), &me, &x); }
  if (before[i].w != LIQUID) { return; }
  // Превращается то, что течёт; где одно твёрдое – оно. Сохнет и греет воздух твёрдое не здесь, а своей поверхностью (airs).
  if (!flows && !there(i, true)) { return; }
  var me = lump(i, !flows);
  // Жидкость накрыла плёнку: та вливается в неё со своим теплом.
  var film = cells[i].film;
  if (massOf(&film) > 0) {
    for (var k = 0u; k < world.kinds; k++) { if (cells[i].film.kg[k] != 0) { carry(i, FILM, me.at, DENSE, k, cells[i].film.kg[k]); } }
    heatOver(i, FILM, me.at, DENSE, cells[i].film.heat);
  }
  var x = brew(me); boil(i, &me, &x); let face = host(c, i); if (flows && face != i) { dry(i, face, 1f, &me, &x); }
}
