// Частицы куска отмечают на гранях сетки, сколько там занято: тем же весом, каким потом давление грани толкает их. Поэтому край куска ходит плавно, а не клетками.
@group(0) @binding(6) var<storage, read_write> mixes: array<Mix>;
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; if (p >= world.count || place[p].y < -500 || mixes[p].apart == 0) { return; }
  let x = place[p].xyz;
  for (var a = 0u; a < 3u; a++) {
    let s = spot(x, a);
    for (var k = 0u; k < 8u; k++) {
      let i = node(foot(x, s, k, a)); atomicAdd(&clump[slot(i, TAKES + a)], i32(share(corner(k), s.part) * mixes[p].part * STAMP)); atomicMax(&clump[slot(i, OWNER)], i32(mixes[p].apart));
    }
  }
}
