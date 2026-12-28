// Слои тянут друг друга и цепляются за стенку. Сколько один потерял, столько другой получил. Прибавку применит edges. Скорость – до тяжести этого шага.
@group(0) @binding(2) var<storage, read_write> seen: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(7) var<storage, read_write> press: array<f32>;
@group(0) @binding(6) var<storage, read_write> ease: array<vec4f>;
@group(0) @binding(3) var<storage, read_write> clump: array<i32>; // вторая ячейка из 24 – сколько здесь частиц, держащих форму
// Внутри куска слои не трутся: он едет целиком.
fn firm_(c: vec3i) -> bool { return all(c >= vec3i(0)) && all(c < vec3i(world.cells)) && clump[node(vec3u(c)) * 24u + 1u] > 0; }
fn kind(c: vec3i) -> f32 { if (any(c < vec3i(0)) || any(c >= vec3i(world.cells))) { return SOLID; } return before[node(vec3u(c))].w; }
fn thickness(c: vec3i) -> f32 { return ease[node(vec3u(c))].w; }
// Трение только выравнивает. Соседей шесть, и с каждым можно обменяться не больше чем шестой частью:
// тогда новая скорость всегда лежит между старыми, и разогнать воду трением нельзя.
fn share6(k: f32) -> f32 { return min(k, 1f / 6); }
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; }
  let i = node(c); let q = vec3i(c); var gain = vec3f(0); let h = world.size;
  for (var a = 0u; a < 3u; a++) {
    var e = vec3i(0); e[a] = 1;
    if (kind(q) != LIQUID || kind(q - e) != LIQUID) { continue; }
    var m: Mix; for (var k = 0u; k < world.kinds; k++) { m.kg[k] = held(i, k); }
    m.heat = held(i, HEAT);
    if (massOf(&m) <= 0) { continue; } // вода здесь только по соседям: тереться нечему
    let all = blend(&m, seen[i].x); let own = all.viscosity / max(all.density, 1f); let u = before[i][a];
    
    // Как быстро вода здесь меняет скорость: тяжесть и давление прошлого шага.
    let x = (vec3f(c) + 0.5) * h; let change = abs((height(x - vec3f(e) * h) - height(x)) / h - (press[i] - press[i - stride()[a]]) / world.dt);
    let mine = 0.5 * (thickness(q) + thickness(q - e)) + own;
    for (var k = 0u; k < 6u; k++) {
      let b = k % 3u; var o = vec3i(0); o[b] = select(-1, 1, k > 2u); let r = q + o;
      let one = kind(r); let two = kind(r - e);
      if (one == LIQUID && two == LIQUID) {
        if (firm_(q) && firm_(q - e) && firm_(r) && firm_(r - e)) { continue; }
        gain[a] += share6(0.5 * (mine + 0.5 * (thickness(r) + thickness(r - e)) + own) / (h * h) * world.dt) * (before[node(vec3u(r))][a] - u);
      } else if (b != a && (one == SOLID || two == SOLID)) {
        let part = 0.5 * (f32(one == SOLID) + f32(two == SOLID));
        gain[a] -= sign(u) * min(part * max(rub(abs(u), 0.5 * h, own), sway(abs(u), change, own)) / h * world.dt, share6(1f) * abs(u));
      }
    }
  }
  ease[i].x = gain.x; ease[i].y = gain.y; ease[i].z = gain.z;
}
