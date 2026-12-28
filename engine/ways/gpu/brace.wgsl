// Кусок, который прирос или которого держат, жидкости не поддаётся: для неё он движущаяся стенка. В уравнении давления его масса бесконечна.
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> ease: array<vec4f>;
const NOTHING = 0.000001; // лёгкость бесконечно тяжёлого: ноль занят, им отмечены закрытые грани
// Сколько частиц такого куска в клетке и как он движется.
fn rigid(i: u32) -> vec4f {
  let who = number(i); if (who <= 0) { return vec4f(0); }
  let r = u32(who - 1); if (atomicLoad(&clump[slot(r, FIRM)]) == 0) { return vec4f(0); }
  return vec4f(vector(r, SPEED), f32(atomicLoad(&clump[slot(i, COUNT)])) / world.rest);
}
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); let one = rigid(i);
  for (var a = 0u; a < 3u; a++) {
    if (c[a] == 0u || ease[i][a] == 0) { continue; }
    let two = rigid(i - stride()[a]);
    // Полная клетка рядом с пустой – край куска как раз на грани между ними; полупустая рядом с пустой – края здесь ещё нет.
    let shut = clamp(2 * (one.w + two.w) - 1, 0f, 1f); if (shut == 0) { continue; }
    let v = select(two[a], one[a], one.w >= two.w) * world.size / world.dt;
    flow[i][a] = mix(flow[i][a], v, shut); ease[i][a] = max(ease[i][a] * (1 - shut), NOTHING);
  }
}
