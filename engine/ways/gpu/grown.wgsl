// Сколько газа стало в каждом объёме после испарения и нагрева. Меряем в том же шаге, пока ничего не сдвинулось.
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c);
  if (before[i].w == SOLID) { return; }
  let who = owner(c, i);
  if (who <= 0) { return; }
  var m = cells[i].body; var fog = cells[i].grain; add(u32(who - 1), GROWN, amountOf(&m, gasWarmth(&m, &fog)));
}
