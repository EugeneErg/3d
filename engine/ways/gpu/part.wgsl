// Решение кончилось: на гранях, которые вода делит с куском, лежит смесь двух скоростей. Воде оставляем её собственную.
// Со смесью вода у куска ехала бы с ним даром, без ответного толчка, и потом сама его подгоняла: плавающая доска разгонялась бы в спокойной воде.
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> press: array<f32>;
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); if (owner_(i) == 0) { return; } let r = u32(owner_(i) - 1); let weight = weightOf(owner_(i)); let stiff = kept_(i);
  for (var a = 0u; a < 3u; a++) {
    let w = part(c, i, a); if (w == 0 || w >= COVERED) { continue; } // почти всю грань занял кусок – сюда скорость воды продолжит extend
    flow[i][a] = (flow[i][a] - w * rides(c, r, a) - stiff[a] + w * (press[i] - press[i - stride()[a]]) / weight) / (1 - w);
  }
}
