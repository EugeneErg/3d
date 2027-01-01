// Твёрдое и газ. Поверхность там же, где её видит вода: на сколько больше твёрдого в клетке, чем в соседней. Мокрая её часть газа не касается.
// Закон тот же, что у воды: греет или остужает, сохнет; на холодном пар оседает инеем.
fn airs(c: vec3u, i: u32) {
  if (!there(i, true)) { return; } let mine = stiffness(i); var me = lump(i, true); var x = brew(me); let tilt = slope(c, i);
  for (var k = 0u; k < 6u; k++) {
    let j = beside(c, i, k); if (j == i || !gassy(before[j].w)) { continue; } let open = (mine - stiffness(j)) * tilt * (1 - covers(j));
    if (open > 0) { dry(i, j, open, &me, &x); }
  }
}
