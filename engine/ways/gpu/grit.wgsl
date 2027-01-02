// Сыпучее: зёрна держат друг друга трением. Сдвиг, который они выдерживают, не больше доли от давления: |s| ≤ μ·p (Кулон; Друкер и Прагер, 1952). Меньше – стоит намертво, больше – едет, и трение остаётся на пределе.
// Напряжения ищем такие, чтобы в покое ничего не сдвигалось, а где предела не хватает – срезаем до него (Daviet и Bertails-Descoubes, 2016). Помним их с прошлого шага: стоящая куча начинает с готового ответа. Проверено на малой модели, docs/models/heap.cpp.
// Единица та же, что у давления: напряжение, умноженное на шаг и делённое на плотность и клетку, м/с.
@group(0) @binding(2) var<storage, read_write> seen: array<vec4f>; // z – плотность
@group(0) @binding(3) var<storage, read_write> grit: array<vec4f>; // на узел четыре: вдоль осей в клетке (w – μ зёрен), поперёк на рёбрах от угла клетки: yz, zx, xy (w – μ о стенку); и то же второй раз: обход пишет не туда, откуда читает
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> ease: array<vec4f>;
@group(0) @binding(7) var<storage, read_write> press: array<f32>;
@group(0) @binding(8) var<storage, read_write> tries: array<vec4f>; // скорость при нынешних напряжениях
override task = 0; override from_ = 0u; // 0 – скорость, 1 – напряжения, 2 – ответ сетке
const HASTE = 0.45; // доля полного шага: больше половины обход всех клеток разом раскачивается (вывод – в core-grit)
fn straight(c: vec3i) -> vec3f { if (kind(c) != LIQUID) { return vec3f(0); } return grit[node(vec3u(c)) * 4u + from_ * 2u].xyz; }
fn askew(c: vec3i, k: u32) -> f32 { if (any(c < vec3i(0)) || any(c > vec3i(world.cells))) { return 0f; } return grit[node(vec3u(c)) * 4u + from_ * 2u + 1u][k]; }
fn load(c: vec3i) -> f32 { return max(press[node(vec3u(c))], 0f); }
// Грань a клетки c: едет, упёрлась в стенку или там пусто.
const MOVES = 1; const WALL = 0; const EMPTY = -1;
fn face(c: vec3i, a: u32) -> i32 { let one = kind(c); let two = kind(c - along(a)); if (one == SOLID || two == SOLID) { return WALL; } return select(EMPTY, MOVES, one == LIQUID || two == LIQUID); }
fn speed(c: vec3i, a: u32) -> f32 { return tries[node(vec3u(c))][a]; }
// Насколько одна грань обгоняет соседнюю. Стенка стоит; с пустотой сравнивать нечего.
fn apart_(c: vec3i, a: u32, b: u32) -> f32 {
  let d = c - along(b); let one = face(c, a); let two = face(d, a); if (one == EMPTY || two == EMPTY) { return 0f; }
  return select(0f, speed(c, a), one == MOVES) - select(0f, speed(d, a), two == MOVES);
}
fn tugs(c: vec3i, a: u32) -> f32 {
  let b = (a + 1u) % 3u; let d = (a + 2u) % 3u; // поперёк b держит ребро вдоль d, и наоборот
  return straight(c)[a] - straight(c - along(a))[a] + askew(c + along(b), d) - askew(c, d) + askew(c + along(d), b) - askew(c, b);
}
// Как крепко зёрна клетки o прижаты к стенке по соседству, в стороне e; ноль – стенки там нет. Прижимает не среднее давление, а то, что приходится поперёк стенки: когда куча растекается, оно вдвое больше, когда зажата – меньше.
// И ещё полклетки веса до самой стенки: без него тонкий край кучи терял половину трения, выезжал, и за ним расползалась вся куча.
fn presses(o: vec3i, e: vec3i, g: vec3f) -> f32 {
  if (kind(o + e) != SOLID) { return 0f; } let falls = max(dot(g, vec3f(e)), 0f) * world.dt; let most = max(load(o) - dot(abs(vec3f(e)), straight(o)) + 0.5 * falls, 0f);
  return select(most, max(most, flow[node(vec3u(o))].w * falls), kind(o - e) != LIQUID); // над клеткой пусто: на стенку давит ровно то, что в ней лежит, а размытая поверхность у такого слоя врёт
}
fn cut(own: f32, all: f32, most: f32) -> f32 { return select(own, own * most / sqrt(all), all > most * most); }
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) id: vec3u) {
  if (any(id > world.cells)) { return; } let c = vec3i(id); let i = node(id);
  if (task != 1) {
    var v = flow[i].xyz;
    for (var a = 0u; a < 3u; a++) { let what = face(c, a); if (what == WALL) { v[a] = 0; } if (what != MOVES) { continue; } let j = i - stride()[a]; v[a] += tugs(c, a) / between(seen[i].z, seen[j].z); if (task == 0) { v[a] -= ease[i][a] * (press[i] - press[j]); } }
    if (task == 0) { tries[i] = vec4f(v, 0); } else { flow[i] = vec4f(v, flow[i].w); } return;
  }
  let to = i * 4u + (1u - from_) * 2u; let own = grit[i * 4u]; let side = grit[i * 4u + 1u];
  var s = vec3f(0);
  if (kind(c) == LIQUID) {
    let pace = vec3f(speed(c + along(0u), 0u) - speed(c, 0u), speed(c + along(1u), 1u) - speed(c, 1u), speed(c + along(2u), 2u) - speed(c, 2u)); let old = straight(c);
    s = old + HASTE * 0.5 * (pace - (pace.x + pace.y + pace.z) / 3); var all = 0.5 * dot(s, s);
    for (var k = 0u; k < 3u; k++) { let a = along((k + 1u) % 3u); let b = along((k + 2u) % 3u); let mean = 0.25 * (askew(c, k) + askew(c + a, k) + askew(c + b, k) + askew(c + a + b, k)); all += mean * mean; }
    let most = own.w * load(c); s *= select(1f, most / sqrt(all), all > most * most);
  }
  var t = vec3f(0);
  for (var k = 0u; k < 3u; k++) {
    let a = (k + 1u) % 3u; let b = (k + 2u) % 3u; let A = along(a); let B = along(b); let K = along(k);
    let g = pull((vec3f(c) + 0.5 * vec3f(K)) * world.size); var p = 0f; var tight = 0f; var n = 0f; var mean = vec3f(0); var mu = vec2f(0); var full = 0f;
    for (var q = 0; q < 4; q++) { let o = c - A * (q & 1) - B * (q >> 1); let what = kind(o); if (what == SOLID) { continue; } n += 1; if (what != LIQUID) { continue; } full += 1; p += load(o); tight += max(presses(o, A * (2 * (q & 1) - 1), g), presses(o, B * (2 * (q >> 1) - 1), g)); mean += straight(o); let j = node(vec3u(o)) * 4u; mu += vec2f(grit[j].w, grit[j + 1u].w); }
    if (full == 0) { continue; }
    let slip = askew(c, k) + HASTE * 0.25 * (apart_(c, a, b) + apart_(c, b, a)); let firm = n < 4; let most = select(mu.x * p, mu.y * tight, firm) / full / n;
    var all = slip * slip;
    if (!firm) {
      mean /= n; let one = 0.25 * (askew(c, a) + askew(c + K, a) + askew(c - A, a) + askew(c - A + K, a)); let two = 0.25 * (askew(c, b) + askew(c + K, b) + askew(c - B, b) + askew(c - B + K, b));
      all += 0.5 * dot(mean, mean) + one * one + two * two;
    }
    t[k] = cut(slip, all, most);
  }
  grit[to] = vec4f(s, own.w); grit[to + 1u] = vec4f(t, side.w);
}
