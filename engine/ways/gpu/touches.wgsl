// Тепло между плотным соседних клеток и стенками. Твёрдое и текучее одной клетки – разные тела со своими температурами.
fn stiffness(i: u32) -> f32 { if (!there(i, true)) { return 0f; } return min(told(page(i, true), FILLS), 1f); }
// Схватится ли это у поверхности с температурой t. Тогда холод забирают только ближние к ней частицы: лёд нарастает от стенки, а остальная вода ещё тёплая.
fn catches(l: ptr<function, Lump>, t: f32) -> bool {
  if ((*l).has.firm > 0) { return true; }
  for (var k = 0u; k < world.kinds; k++) { if ((*l).mix.kg[k] > 0 && t < world.kind[k].melts) { return true; } } return false;
}
// Сколько тепла прошло от a к b через площадь area за шаг при проводимости w. Больше доли своей теплоёмкости за шаг через одну грань не пройдёт.
fn passes(a: ptr<function, Lump>, b: ptr<function, Lump>, w: f32, area: f32, k: u32, seed: u32) {
  let most = min((*a).heat, (*b).heat) / (8 * world.warming);
  let n = fair(min(w * area, most) * ((*a).t - (*b).t) * world.warming / world.joule, seed);
  enters((*a).at, k, catches(a, (*b).t), -n); enters((*b).at, k - 3u, catches(b, (*a).t), n);
}
// Проводимость между твёрдым и жидким, Вт/(м²·К): закон тот же, что у стенки.
fn wets(hard: ptr<function, Lump>, soft: ptr<function, Lump>, p: f32, g: f32) -> f32 {
  var x = brew(*soft); return through(contact((*hard).t, (*soft).t, p, g, (*soft).has, simmer(&x, p), (*hard).has.emits), (*hard).has.conducts, world.size);
}
// Где проходит граница твёрдого, видно по тому, насколько больше места оно заняло в одной клетке, чем в соседней: сумма по граням даёт её площадь, где бы внутри клетки она ни стояла.
// У наклонной эта сумма больше настоящей площади: во сколько раз – говорит сам наклон.
fn slope(c: vec3u, i: u32) -> f32 {
  var d = vec3f(0); for (var a = 0u; a < 3u; a++) { d[a] = abs(stiffness(beside(c, i, a + 3u)) - stiffness(beside(c, i, a))); }
  let all = d.x + d.y + d.z; return select(1f, length(d) / all, all > 0);
}
// Сколько поверхности клетки i осталось без воды: она начинается внутри этой клетки, а вода стоит уже в следующей. Такая поверхность касается воды той, следующей. back – сторона, где твёрдого больше.
fn bare(c: vec3u, i: u32, back: u32) -> f32 {
  if (there(i, false) || !there(i, true)) { return 0f; }
  let j = beside(c, i, back); if (j == i || solid(j)) { return 0f; } return max(stiffness(j) - stiffness(i), 0f);
}
fn touches(c: vec3u, i: u32) {
  let hard = there(i, true); let soft = there(i, false); if (!hard && !soft) { return; }
  let s = world.size; let g = weighs(c); let mine = stiffness(i); var a: Lump; var b: Lump; if (hard) { a = lump(i, true); } if (soft) { b = lump(i, false); }
  var tilt = 1f; if (world.homes.x > 1u) { tilt = slope(c, i); }
  for (var k = 0u; k < 6u; k++) {
    let j = beside(c, i, k); if (j == i) { continue; }
    if (solid(j)) {
      for (var n = 0u; n < 2u; n++) {
        if (select(soft, hard, n == 0u)) {
          var l = b; if (n == 0u) { l = a; } let part = select((1 - mine) * covers(i), mine, l.stands); let p = absolute(press[i]); var x = brew(l);
          let q = fair(min(through(contact(seen[j].x, l.t, p, g, l.has, simmer(&x, p), emitsAt(j)), conductsOf(j), room[j].w) * part * s * s, l.heat / (8 * world.warming)) * (seen[j].x - l.t) * world.warming / world.joule, l.at + j);
          post(j, BODY, HEAT, -q); enters(l.at, k, catches(&l, seen[j].x), q);
        }
      }
      continue;
    }
    if (k < 3u || before[j].w == SOLID || before[j].w == OUTSIDE) { continue; }
    let his = stiffness(j); let area = s * s;
    if (hard && his > 0) { var o = lump(j, true); passes(&a, &o, 2 * a.has.conducts * o.has.conducts / (a.has.conducts + o.has.conducts) / s, min(mine, his) * area, k, i + j); }
    let runs = there(j, false);
    if (soft && runs) { var o = lump(j, false); passes(&b, &o, 2 * b.has.conducts * o.has.conducts / (b.has.conducts + o.has.conducts) / s, (1 - max(mine, his)) * min(covers(i), covers(j)) * area, k, i + j); }
    if (hard && runs && mine > his) { var o = lump(j, false); passes(&a, &o, wets(&a, &o, absolute(press[j]), g), (mine - his + bare(c, i, k - 3u)) * tilt * covers(j) * area, k, i + j * 3u); }
    if (soft && his > mine) { var o = lump(j, true); var d = c; d[k - 3u] += 1u; passes(&b, &o, wets(&o, &b, absolute(press[i]), g), (his - mine + bare(d, j, k)) * tilt * covers(i) * area, k, i + j * 3u); }
  }
}
