// Кого проверять на прочность: оценка сверху, во сколько раз давящее могло бы растянуть самое тонкое место. Почти всем далеко до предела.
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let i = id.x; if (i >= last()) { return; } fate[i].charge = 0; let b = body[i]; if (b.alive == 0 || b.light == 0 || b.planes.y == 0) { return; }
  let s = stuff[u32(b.kind) * 2u]; if (1 / (b.light * stuff[u32(b.kind) * 2u + 1u].y) < 2 * yard.crumb) { return; } // мельче делить не будем
  var r = b.reach; for (var k = 0u; k < b.planes.y; k++) { r = min(r, shape[b.planes.x + k].w); }
  // Сечение не меньше квадрата со стороной 2r, плечо не больше половины reach: растяжение, сдвиг и изгиб по максимуму.
  let press = f32(atomicLoad(&crowd.jolt[i * JOLT + 7u])); if (press * (2.5 / 4 + 0.375 * b.reach / r) / (r * r) < s.y) { return; }
  suspect[atomicAdd(&crowd.suspects, 1u)] = i;
}
