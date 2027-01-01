// Сплошные струи: где ось и какой радиус, по закону струи (ways/gpu/gather). Частицы тут только отметки вдоль оси: нить бывает тоньше миллиметра, а до следующей частицы в ней – сантиметры.
struct Field { cells: vec3u, size: f32, dust: f32, density: f32, count: u32, fine: u32 }
@group(0) @binding(0) var<uniform> field: Field;
@group(0) @binding(1) var<storage, read> place: array<vec4f>;
@group(0) @binding(2) var<storage, read> mixes: array<f32>;
@group(0) @binding(3) var<storage, read> motion: array<vec4f>; // у струи на месте наклонов – какова нить (world/thread)
@group(0) @binding(4) var<storage, read_write> best: array<atomic<u32>>; // на клетку: чья отметка ближе вдоль оси
@group(0) @binding(5) var twine: texture_storage_3d<rgba16float, write>; // от середины клетки до оси, клеток, и радиус струи там же; меньше нуля – за её концом; ноль – струи рядом нет
const NONE = 0xffffffffu; const NAMES = 20u; // сколько бит на номер частицы, остальные – расстояние
struct Mark { at: vec3f, t: Thread } // точка оси рядом с частицей и какова там нить
fn markOf(p: u32) -> Mark { let t = threadOf(motion[p * 3u], motion[p * 3u + 1u], motion[p * 3u + 2u]); return Mark(place[p].xyz - t.off, t); }
fn yardOf(c: vec3u) -> u32 { return c.x + field.cells.x * (c.y + field.cells.y * c.z); }
fn from_(c: vec3u, m: Mark) -> vec4f { let r = (vec3f(c) + 0.5) * field.size - m.at; let l = dot(r, m.t.way); return vec4f(r - l * m.t.way, l); } // поперёк и вдоль, м
@compute @workgroup_size(4, 4, 4) fn wipe(@builtin(global_invocation_id) c: vec3u) { if (all(c < field.cells)) { atomicStore(&best[yardOf(c)], NONE); } }
@compute @workgroup_size(64) fn mark(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; if (p >= field.count || left_(place[p]) || mixes[p * MIX + JET] <= 0) { return; } let m = markOf(p); if (m.t.up < 0) { return; }
  // Частица отвечает за нить до следующей, а если та уже упала – до лужи. Ниже никого – это круглый конец.
  let h = field.size; let end = select(max(m.t.down, 0f), m.t.wide + 1.5 * h, m.t.down == 0); let reach = m.t.wide * max(m.t.next, 1f) + 1.5 * h; let a = m.at - (m.t.up + select(0f, 1.5 * h, m.t.up > 0)) * m.t.way; let b = m.at + end * m.t.way;
  let lo = vec3u(max((min(a, b) - reach) / h, vec3f(0))); let hi = vec3u(clamp((max(a, b) + reach) / h, vec3f(0), vec3f(field.cells) - 1));
  for (var z = lo.z; z <= hi.z; z++) { for (var y = lo.y; y <= hi.y; y++) { for (var x = lo.x; x <= hi.x; x++) {
    let c = vec3u(x, y, z); let r = from_(c, m); let past = max(max(r.w - max(m.t.down, 0f), -m.t.up - r.w), 0f); if (length(r.xyz) > reach || r.w > end || past > 1.5 * h + m.t.wide) { continue; }
    atomicMin(&best[yardOf(c)], (u32(min(past / h * 128, 4095f)) << NAMES) | p);
  } } }
}
@compute @workgroup_size(4, 4, 4) fn spin(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= field.cells)) { return; } let b = atomicLoad(&best[yardOf(c)]); if (b == NONE) { textureStore(twine, c, vec4f(0)); return; }
  let m = markOf(b & ((1u << NAMES) - 1u)); let r = from_(c, m); var wide = m.t.wide;
  // Между частицами скорость меняется ровно, а сечение – как единица на скорость. За концом – остаток полушара, срезанного на двух третях радиуса (strand).
  if (m.t.down > 0) { wide = m.t.wide / sqrt(mix(1f, 1 / (m.t.next * m.t.next), clamp(r.w / m.t.down, 0f, 1f))); }
  else if (r.w > 0 && m.t.down == 0) { let whole = m.t.wide * 3 / sqrt(5f); let d = 2 * whole / 3 + r.w; wide = select(whole - d, sqrt(max(whole * whole - d * d, 0f)), d < whole); }
  if (m.t.up > 0 && r.w < -m.t.up) { wide = m.t.up + r.w; } // выше носика нити нет
  textureStore(twine, c, vec4f(-r.xyz, wide) / field.size);
}
