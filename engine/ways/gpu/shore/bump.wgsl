// Толчки от капель (stop) – телу сразу: к следующему шагу его строка в таблице будет уже другой.
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let i = id.x; if (i >= points.hulks || hulks[i].light == 0) { return; }
  let v = vec3f(total(i, LEAN), total(i, LEAN + 1u), total(i, LEAN + 2u)) / float(i, KG) * world.size / world.dt; let w = eased(i, vec3f(total(i, LEAN + 3u), total(i, LEAN + 4u), total(i, LEAN + 5u))) / world.dt;
  hulks[i].speed += v; hulks[i].water += v; hulks[i].spin += w; hulks[i].swirl += w;
}
