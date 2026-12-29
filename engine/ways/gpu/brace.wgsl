// Насколько грань поддаётся давлению: жидкость сама по себе, кусок – по своей плотности, приросший – совсем нет.
@group(0) @binding(6) var<storage, read_write> ease: array<vec4f>;
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); if (owner_(i) == 0) { return; }
  for (var a = 0u; a < 3u; a++) { let w = part(c, i, a); let t = f32(atomicLoad(&clump[slot(i, TAKES + a)])) / (STAMP * world.rest);
    // Точки куска делят грань между собой: вместе им достаётся ровно та её часть, что считается куском. Там, где рядом нет воды, это вся грань, сколько бы точек на неё ни пришлось:
    // иначе давление внутри куска, которого в жизни нет, толкало бы его за край, и он сам разгонялся бы по спокойной воде.
    keep3(i, a, 1 / max(t, select(1f, 1e-6, w == 1)));
    if (w > 0 && ease[i][a] > 0) { ease[i][a] = mix(ease[i][a], 1 / weightOf(owner_(i)), w); } }
}
