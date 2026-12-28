// Давление прошлого шага у объёма одно на все его клетки.
// Полость без газа внутри сжатой жидкости не живёт: пустоту раскрывает только давление ниже давления пара. Значит, это не полость,
// а место, где частицы легли реже, и там по-прежнему жидкость. Иначе такая клетка втягивала бы воду с силой целой атмосферы.
// В настоящей пустоте давления нет ни в газе, ни в жидкости у поверхности, и она остаётся пустотой.
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c);
  if (before[i].w != AIR || label(i) <= 0) { return; }
  let r = u32(label(i) - 1);
  press[i] = sum(r, LAST) * 16 / max(sum(r, VOLUME), 0.001);
  if (pressureOf(sum(r, AMOUNT), sum(r, VOLUME)) < 0.05 * (absolute(press[i]) - 100)) { before[i].w = LIQUID; atomicStore(&pile[i * PILE + LABEL], NONE); }
}
