// Слои тянут друг друга и цепляются за стенку. Сколько один потерял, столько другой получил. Прибавку применит edges. Скорость – до тяжести этого шага.
@group(0) @binding(2) var<storage, read_write> seen: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(7) var<storage, read_write> press: array<f32>;
@group(0) @binding(6) var<storage, read_write> ease: array<vec4f>;
fn kind(c: vec3i) -> f32 { if (any(c < vec3i(0)) || any(c >= vec3i(world.cells))) { return SOLID; } return before[node(vec3u(c))].w; }
fn thick(i: u32, j: u32) -> f32 { return 0.5 * (ease[i].w + ease[j].w); }
// Два слоя разной вязкости – сопротивления подряд (Патанкар, 1980).
fn series(one: f32, two: f32) -> f32 { return 2 * one * two / max(one + two, 1e-30); }
// Трение только выравнивает. Соседей шесть, и с каждым можно обменяться не больше чем шестой частью:
// тогда новая скорость всегда лежит между старыми, и разогнать воду трением нельзя.
const SIXTH = 1f / 6;
// Грань скорости a между клетками i и j: чья она и сколько там весит кубометр. Ноль – ничего нет.
struct Layer { i: u32, j: u32, firm: bool, density: f32 }
fn layer(c: vec3i, a: u32) -> Layer {
  let i = node(vec3u(c)); let j = i - stride()[a]; var l = Layer(i, j, shut(i, j) >= 0.5, 0f);
  if (l.firm) { l.density = weightAt(holder(i, j)); } else if (seen[i].z + seen[j].z > 0) { l.density = between(seen[i].z, seen[j].z); }
  return l;
}
// Трение слоя жидкости о твёрдое, что движется мимо него со скоростью u, м²/с². Стенка это или кусок – закон один.
fn grip(l: Layer, c: vec3i, a: u32, u: f32) -> f32 {
  let i = select(l.i, l.j, seen[l.i].z == 0); var m: Mix; for (var k = 0u; k < world.kinds; k++) { m.kg[k] = held(i, k); } m.heat = held(i, HEAT);
  let all = blend(&m, seen[i].x); let own = all.viscosity / max(all.density, 1f); let h = world.size;
  // Как быстро вода здесь меняет скорость: тяжесть и давление прошлого шага.
  let x = (vec3f(c) + 0.5) * h; var y = x; y[a] -= h; let change = abs((height(y) - height(x)) / h - (press[l.i] - press[l.j]) / (l.density * world.dt));
  return max(rub(u, 0.5 * h, own), sway(u, change, own));
}
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; }
  let i = node(c); let q = vec3i(c); var gain = vec3f(0); let h = world.size;
  for (var a = 0u; a < 3u; a++) {
    var e = vec3i(0); e[a] = 1;
    if (kind(q) != LIQUID || kind(q - e) != LIQUID) { continue; }
    let me = layer(q, a); if (me.density == 0) { continue; } let u = before[i][a];
    for (var k = 0u; k < 6u; k++) {
      let b = k % 3u; var o = vec3i(0); o[b] = select(-1, 1, k > 2u); let r = q + o;
      let hard = f32(kind(r) == SOLID) + f32(kind(r - e) == SOLID); let soft = kind(r) == LIQUID && kind(r - e) == LIQUID;
      if (!soft && hard == 0) { continue; }
      // За гранью – стенка, кусок или такая же жидкость. Стенка стоит и толчка не чувствует.
      var he = Layer(me.i, me.j, true, HEAVY); var slip = -u;
      if (soft) { he = layer(r, a); slip = before[he.i][a] - u; }
      if (he.density == 0 || (me.firm && he.firm)) { continue; }
      var push = 0f; // толчок на кубометр
      if (me.firm || he.firm) {
        if (b == a) { continue; } // спереди и сзади твёрдого не трение, а давление
        var wet = me; if (me.firm) { wet = he; }
        push = select(0.5 * hard, 1f, soft) * wet.density * grip(wet, select(q, r, me.firm), a, abs(slip)) / h * world.dt;
      } else { push = series(thick(me.i, me.j), thick(he.i, he.j)) / (h * h) * world.dt * abs(slip); }
      push = sign(slip) * min(push, SIXTH * min(me.density, he.density) * abs(slip));
      gain[a] += push / me.density;
    }
  }
  ease[i].x = gain.x; ease[i].y = gain.y; ease[i].z = gain.z;
}
