// Держатель ведёт кусок за одну его частицу: не поворачивает и не быстрее, чем рука.
fn led(i: u32) -> bool { if (world.hold.w < 1) { return false; } let p = u32(world.hold.w) - 1u; return piece(p) == i32(i) + 1; }
// Движение целого куска с тем же импульсом и моментом, что было у его частиц (Carlson и др., 2004). Энергии от этого не прибавится.
const REACH = 0.4; // м/с
fn got(i: u32, k: u32, unit: f32) -> f32 { return f32(atomicLoad(&clump[slot(i, k)])) / unit; }
fn got3(i: u32, k: u32, unit: f32) -> vec3f { return vec3f(got(i, k, unit), got(i, k + 1u, unit), got(i, k + 2u, unit)); }
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); if (number(i) != i32(i) + 1) { return; }
  let m = max(got(i, MASS, masses()), 0.01); let at = got3(i, PLACE, masses()) / m; var v = got3(i, PUSH, speeds()) / m;
  let l = got3(i, TURN, turns()) - m * cross(at, v); let d = got3(i, SPREAD, spreads()) - m * at * at; let e = got3(i, SPREAD + 3u, spreads()) - m * at * at.yzx; // e: xy, yz, zx
  // Каждая частица – ещё и кубик в полклетки: у него свой момент.
  let own = m / 24; let a = max(d.y, 0f) + max(d.z, 0f) + own; let b = max(d.x, 0f) + max(d.z, 0f) + own; let g = max(d.x, 0f) + max(d.y, 0f) + own;
  let n = mat3x3f(vec3f(b * g - e.y * e.y, e.x * g + e.y * e.z, e.x * e.y + b * e.z), vec3f(e.x * g + e.y * e.z, a * g - e.z * e.z, a * e.y + e.x * e.z), vec3f(e.x * e.y + b * e.z, a * e.y + e.x * e.z, a * b - e.x * e.x));
  let whole = a * n[0].x - e.x * n[0].y - e.z * n[0].z; let solid = whole > 0.0001 * a * b * g; let lazy = select(0f, 1 / whole, solid); var spin = l; var w = n * l * lazy;
  let stuck = atomicLoad(&clump[slot(i, STUCK)]) > 0; let held = led(i);
  if (held) { v = (world.hold.xyz - place[u32(world.hold.w) - 1u].xyz) / world.size; v *= min(1f, REACH * world.dt / world.size / max(length(v), 1e-6)); w = vec3f(0); }
  if (stuck) { v = vec3f(0); w = vec3f(0); }
  atomicStore(&clump[slot(i, FIRM)], i32(stuck || held));
  // Кусок меньше клетки сетка не различает: он едет вместе с жидкостью, пока его не держат.
  let room_ = got(i, WEIGHT, masses()); atomicStore(&clump[slot(i, WEIGHT)], bitcast<i32>(select(0f, m / max(room_, 0.01), room_ >= world.rest || stuck || held)));
  // Больше половины радиана за шаг не поворачиваем: дальше дуга уже не похожа на поворот.
  let calm_ = min(1f, 0.5 / max(length(w), 0.0001)); w *= calm_; spin *= calm_;
  store3(i, COM, at); store3(i, SPEED, v); store3(i, SPIN, w); store3(i, NEXT, w);
  for (var k = 0u; k < 6u; k++) { atomicStore(&clump[slot(i, HIT + k)], 0); }
  for (var k = 0u; k < 6u * PRESSES; k++) { atomicStore(&touch[hand(i, k)], 0); }
  for (var k = 0u; k < 3u; k++) { write(i, MOMENT + k, spin[k]); }
  store3(i, LAZY, vec3f(n[0].x, n[1].y, n[2].z) * lazy); store3(i, LAZY + 3u, vec3f(n[1].x, n[2].y, n[2].x) * lazy); atomicStore(&clump[slot(i, KG)], bitcast<i32>(m));
}
