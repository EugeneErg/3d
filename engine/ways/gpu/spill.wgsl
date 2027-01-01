// Через край. Жидкость вышла за кромку, и под ней пусто: дальше её держит не сетка, а нить. Кромка – такой же носик, как у крана, только его размера никто не задал.
// Капли под кромкой сами встают через волну Рэлея и Тейлора (drips): к нити ближе половины волны вода стекает, дальше начинается новая.
@group(0) @binding(2) var<storage, read_write> motion: array<vec4f>;
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> mixes: array<Mix>;
@group(0) @binding(8) var<storage, read_write> room: array<vec4f>;
override task = 0; // 0 – стереть заявки; 1 – заявить; 2 – кому досталось, тот цепляется. К одной нити за раз – одна, остальные заявляют снова
const NEW = 2u * ROOM + 1; const NOBODY = 0xffffffffu; const NEVER = 0xfffffffeu;
fn claimOf(slot: u32) -> u32 { return ROOM + 1 + slot; }
// Вышла ли за кромку: сбоку снизу стенка, на которой лежит жидкость, а прямо под частицей две клетки пусто.
fn spills(p: u32) -> bool {
  if (p >= world.count || left_(place[p]) || mixes[p].jet > 0 || mixes[p].apart > 0 || mixes[p].part <= 0) { return false; }
  let x = place[p].xyz; let c = vec3i(cellOf(x)); let g = pull(x); let h = abs(g); let a = select(select(2u, 1u, h.y >= h.z), 0u, h.x >= max(h.y, h.z)); var e = vec3i(0); e[a] = select(-1, 1, g[a] > 0);
  for (var k = 1; k < 3; k++) { let q = c + k * e; if (!open_(q) || before[node(vec3u(q))].w == LIQUID) { return false; } }
  for (var k = 0u; k < 4u; k++) { var l = vec3i(0); l[(a + 1 + (k >> 1u)) % 3u] = select(-1, 1, (k & 1u) == 1u); let q = c + l; if (open_(q) && !open_(q + e) && flow[node(vec3u(q))].w > 0) { return true; } }
  return false;
}
// К какой нити ей ближе; NEW – ни к какой, нужна своя.
fn wanted(p: u32) -> u32 {
  if (!spills(p)) { return NEVER; } var m = mixes[p]; let x = place[p].xyz; var near = 0.5 * drips(tensionOf(&m), blend(&m, denseWarmth(&m)).density, length(pull(x))); var to = NEW; let n = min(atomicLoad(&list[0]), ROOM);
  for (var k = 0u; k < n; k++) { let q = atomicLoad(&list[1 + k]); let b = beads[q]; if (b.up != HUNG || b.speed > 0 || b.torn != 0 || !flies(q)) { continue; } let d = length(b.mouth.xyz - x); if (d < near) { near = d; to = claimOf(k); } }
  return to;
}
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; if (task == 0) { if (p <= ROOM) { atomicStore(&list[claimOf(p)], NOBODY); } return; }
  let to = wanted(p); if (to == NEVER) { return; } if (task == 1) { atomicMin(&list[to], p); return; } if (atomicLoad(&list[to]) != p) { return; }
  let mine = atomicAdd(&list[0], 1u); if (mine >= ROOM) { return; } atomicStore(&list[1 + mine], p);
  let x = place[p].xyz; let g = pull(x); let down = g / max(length(g), 1e-6); let v = vec3f(motion[p * 3u].x, motion[p * 3u + 1u].x, motion[p * 3u + 2u].x); let fall = dot(v, down); var m = mixes[p];
  var b = Bead(HUNG, 0, mine, 0, 0, max(fall, 0f), 0, 0, vec4f(x, 0.25 * drips(tensionOf(&m), blend(&m, denseWarmth(&m)).density, length(g))), vec4f(v - fall * down, 0));
  if (to != NEW) { // над прежней верхней: носик у них общий
    let q = atomicLoad(&list[to - ROOM]); let was = beads[q]; b.mouth = was.mouth; b.down = i32(q) + 1; b.s = was.s - max(dot(place[q].xyz - x, down), world.size * 1e-3); beads[q].up = i32(p) + 1;
  }
  let off = x - b.mouth.xyz; let t = Thread(v, off - dot(off, down) * down, 0, b.mouth.w, 0, down, 1); for (var c = 0u; c < 3u; c++) { motion[p * 3u + c] = threadRow(t, c); }
  beads[p] = b; mixes[p].jet = 1;
}
