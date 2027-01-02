// Тело едет шаг: его ведёт всё, что знает процессор (drive), и вода – давление (GIVEN) и трение (HAUL), уже отвеченные внутри решений, и рука, сложенная точками. Сколько дала вода, запоминаем для процессора.
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let i = id.x; if (i >= points.hulks) { return; } var h = hulks[i];
  let push = vec3f(total(i, LEAN), total(i, LEAN + 1u), total(i, LEAN + 2u)); let turn = vec3f(total(i, LEAN + 3u), total(i, LEAN + 4u), total(i, LEAN + 5u));
  let v = (vector(i, GIVEN) + hauled(i, vec3f(0)) + push / float(i, KG)) * world.size / world.dt; let w = (vector(i, GIVEN + 3u) + vector(i, HAUL + 3u) - vector(i, START + 3u) + eased(i, turn)) / world.dt;
  if (h.light == 0) { h.at += h.speed * world.dt; hulks[i] = h; return; }
  h.water += v; h.swirl += w;
  let speed = h.speed + v + h.drive * world.dt; let spin = h.spin + w + h.whirl * world.dt;
  h.at += (h.speed + speed) * world.dt / 2; h.turn = led(h.turn, (h.spin + spin) * world.dt / 2); h.speed = speed; h.spin = spin; hulks[i] = h;
}
