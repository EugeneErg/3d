// Кусок жёсткий: все его грани движутся вместе. Решатель же даёт каждой грани поддаться порознь – так его ответ всегда устойчив.
// Разницу между тем и другим кладём в скорость граней и решаем дальше. Повторяя это, приходим ровно к жёсткому куску: поддаться порознь всегда легче, чем вместе,
// поэтому каждая поправка меньше прошлой, как бы лёгок ни был кусок и как бы тонок ни был слой воды под ним.
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> press: array<f32>;
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); if (owner_(i) == 0) { return; } let was = vector(i, STIFF); var now = vec3f(0);
  for (var a = 0u; a < 3u; a++) {
    let w = part(c, i, a); let weight = weightOf(owner_(i)); if (w == 0 || weight == HEAVY) { continue; }
    let r = u32(owner_(i) - 1); let whole = (vector(r, GIVEN) + cross(vector(r, GIVEN + 3u), arm(c, r, a)))[a] * world.size / world.dt;
    now[a] = w * (whole + (press[i] - press[i - stride()[a]]) / weight); flow[i][a] += now[a] - was[a];
  }
  store3(i, STIFF, now);
}
