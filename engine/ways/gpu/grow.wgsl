// Жизнь пузыря за шаг: родился, вырос, оторвался, всплыл, лопнул.
fn release(b: Bubble) {
  let free = MANY - world.sites;
  for (var k = 0; k < 6; k++) {
    let j = world.sites + u32(atomicAdd(&tray[0], 1)) % free;
    if (bubbles[j].alive == 0) { bubbles[j] = b; return; }
  }
}
fn topOf(b: Bubble, up: vec3f) -> vec3f { return clamp(b.at + up * b.r * 0.7, vec3f(0.0001), vec3f(world.cells) * world.size - 0.0001); }
// Пузырь есть, только пока вокруг жидкость. Коснулся воздуха любым боком – это уже не пузырь.
fn bare(b: Bubble) -> bool {
  if (kindAt(b.at) != LIQUID) { return true; }
  for (var k = 0u; k < 14u; k++) {
    var way = vec3f(0);
    if (k < 6u) { way[k % 3u] = select(-1f, 1f, k > 2u); }
    else { way = (vec3f(vec3u(k & 1u, (k >> 1u) & 1u, (k >> 2u) & 1u)) * 2 - 1) * 0.577; }
    let kind = kindAt(b.at + way * max(b.r * 0.85, 0.0001));
    if (gassy(kind)) { return true; }
  }
  return false;
}
// Газ достаётся клетке, в которой пузырь лопнул.
fn burst(b: Bubble, x: vec3f) {
  let j = node(cellOf(x)) * 24u; let cell = world.size * world.size * world.size;
  atomicAdd(&pile[j + 19u], i32(min(b.own / cell, 60000f) * 8192f)); atomicAdd(&pile[j + 20u], i32(min(b.vapour / cell, 60000f) * 8192f));
}
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let n = id.x;
  if (n >= MANY) { return; }
  var b = bubbles[n];
  if (n < world.sites) {
    let site = sites[n]; let x = site.at + site.n * world.size * 0.5;
    if (kindAt(x) != LIQUID) { bubbles[n].alive = 0; return; }
    let i = node(cellOf(x)); let p = absolute(press[i]); let t = room[i].w; let g = pull(x); let force = length(g);
    // Слой у горячей стенки перегрет сильнее воды над ним. Часть тепла плитки 2 × 2 клетки уходит прямо в пар.
    let skin = t - boiling(p) + site.watts / (4 * world.size * world.size) / film(0.003);
    if (b.alive == 0) {
      if (skin < site.need) { return; }
      b = Bubble(site.at + site.n * TINY, 1, vec3f(0), 0, 0, TINY * TINY * TINY * 4.19 * p / ATMOSPHERE * ROOM / t, TINY, 0);
    }
    let gift = site.watts * clamp((skin - site.need) / 6 + 0.1, 0f, 1f) * world.dt / latent(t);
    b.vapour = max(b.vapour + trade(b, gift), 0f);
    b.r = resize(b, t, p); b.age += world.dt;
    if (b.r < TINY * 0.5) { bubbles[n].alive = 0; return; }
    let up = -g / max(force, 0.000001);
    if (2 * b.r > parting(force)) { b.age = min(b.age, 100f); b.v += up * min(2 * force * world.dt, ascent(force, 2 * b.r)); }
    b.into += length(b.v) * world.dt; // насколько уже отошёл от стенки
    b.at = site.at + site.n * b.r + up * b.into;
    let head = topOf(b, up);
    if (bare(b)) { burst(b, head); b.alive = 0; b.into = 0; bubbles[n] = b; return; }
    if (b.into > 0.4 * b.r) { b.into = 0; b.age = 0; release(b); b.alive = 0; }
    bubbles[n] = b;
    return;
  }
  if (b.alive == 0) { return; }
  let s = world.size; let top = vec3f(world.cells) * s;
  let i = node(cellOf(b.at)); let g = pull(b.at); let force = length(g); let up = -g / max(force, 0.000001);
  let p = absolute(press[i]); let t = room[i].w;
  let head = topOf(b, up);
  if (bare(b)) {
    burst(b, head);
    bubbles[n].alive = 0; return;
  }
  b.vapour = max(b.vapour + trade(b, 0f), 0f);
  b.r = resize(b, t, p);
  if (b.r < TINY) { bubbles[n].alive = 0; return; }
  // Жидкость несёт, тяжесть поднимает, крупнее полутора миллиметров – ещё и виляет.
  let st = stride();
  let around = 0.5 * (before[i].xyz + vec3f(before[i + st.x].x, before[i + st.y].y, before[i + st.z].z));
  let rate = ascent(force, 2 * b.r); let turn = 6.283 * (5 * b.age + chance(n, 7u));
  let side = normalize(cross(up, vec3f(0.31, 0.2, 0.93)) + vec3f(0.0001));
  let sway = (side * cos(turn) + cross(up, side) * sin(turn)) * rate * 0.35 * smoothstep(0.0006, 0.0012, b.r);
  b.v += (around + up * rate + sway - b.v) * min(1f, world.dt / 0.04);
  b.at = clamp(b.at + b.v * world.dt, min(vec3f(b.r), top * 0.5), max(top - b.r, top * 0.5));
  b.age += world.dt;
  bubbles[n] = b;
}
