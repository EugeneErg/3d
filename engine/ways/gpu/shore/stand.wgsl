// Точка отмечает, в какой клетке и на каких гранях стоит её тело. Место в клетке одно на все тела: воде важно, сколько там занято, а чьё это, спрашивают у грани; ключ – любое из тел, оно нужно тем, кто выпускает из него воду (out).
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; if (p >= points.many) { return; } let m = markOf(p); if (!m.inside || m.bulk <= 0) { return; } let i = node(cellOf(m.x)); let mine = i32(m.r) + 1;
  tread(m.x, m.bulk, mine); atomicAdd(&clump[slot(i, COUNT)], 1); atomicMax(&clump[slot(i, KEY)], mine); atomicAdd(&clump[slot(i, BULK_)], i32(m.bulk * STAMP));
}
