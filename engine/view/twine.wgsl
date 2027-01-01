// Сплошные струи: где ось и какой радиус, по закону струи (ways/gpu/gather). Частицы тут только отметки вдоль оси: нить бывает тоньше миллиметра, а до следующей частицы в ней – сантиметры.
struct Field { cells: vec3u, size: f32, dust: f32, density: f32, count: u32, fine: u32 }
@group(0) @binding(0) var<uniform> field: Field;
@group(0) @binding(1) var<storage, read> place: array<vec4f>;
@group(0) @binding(2) var<storage, read> mixes: array<f32>;
@group(0) @binding(3) var<storage, read> motion: array<vec4f>; // у струи на месте наклонов: сдвиг от оси, м; докуда нить ниже неё, м, радиус, м, докуда нить выше неё, м (меньше нуля – ещё в кране); куда летит, длиной во столько, во сколько раз следующая толще
@group(0) @binding(4) var<storage, read_write> best: array<atomic<u32>>; // на клетку: чья отметка ближе вдоль оси
@group(0) @binding(5) var twine: texture_storage_3d<rgba16float, write>; // от середины клетки до оси, клеток, и радиус струи там же; меньше нуля – за её концом; ноль – струи рядом нет
const NONE = 0xffffffffu; const NAMES = 20u; // сколько бит на номер частицы, остальные – расстояние
struct Mark { at: vec3f, way: vec3f, next: f32, ahead: f32, wide: f32, back: f32 }
fn markOf(p: u32) -> Mark { let a = motion[p * 3u]; let b = motion[p * 3u + 1u]; let c = motion[p * 3u + 2u].yzw; let l = max(length(c), 1e-6); return Mark(place[p].xyz - a.yzw, c / l, l, b.y, b.z, b.w); }
fn yardOf(c: vec3u) -> u32 { return c.x + field.cells.x * (c.y + field.cells.y * c.z); }
fn from_(c: vec3u, m: Mark) -> vec4f { let r = (vec3f(c) + 0.5) * field.size - m.at; let l = dot(r, m.way); return vec4f(r - l * m.way, l); } // поперёк и вдоль, м
@compute @workgroup_size(4, 4, 4) fn wipe(@builtin(global_invocation_id) c: vec3u) { if (all(c < field.cells)) { atomicStore(&best[yardOf(c)], NONE); } }
@compute @workgroup_size(64) fn mark(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; if (p >= field.count || left_(place[p]) || mixes[p * MIX + JET] <= 0) { return; } let m = markOf(p); if (m.back < 0) { return; }
  // Частица отвечает за нить до следующей, а если та уже упала – до лужи. Ниже никого – это круглый конец.
  let h = field.size; let end = select(m.ahead, m.wide + 1.5 * h, m.ahead == 0); let reach = m.wide * max(m.next, 1f) + 1.5 * h; let a = m.at - m.back * m.way; let b = m.at + end * m.way;
  let lo = vec3u(max((min(a, b) - reach) / h, vec3f(0))); let hi = vec3u(clamp((max(a, b) + reach) / h, vec3f(0), vec3f(field.cells) - 1));
  for (var z = lo.z; z <= hi.z; z++) { for (var y = lo.y; y <= hi.y; y++) { for (var x = lo.x; x <= hi.x; x++) {
    let c = vec3u(x, y, z); let r = from_(c, m); let past = max(max(r.w - m.ahead, -m.back - r.w), 0f); if (length(r.xyz) > reach || r.w > end || past > 1.5 * h + m.wide || (m.back > 0 && r.w < -m.back)) { continue; }
    atomicMin(&best[yardOf(c)], (u32(min(past / h * 128, 4095f)) << NAMES) | p);
  } } }
}
@compute @workgroup_size(4, 4, 4) fn spin(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= field.cells)) { return; } let b = atomicLoad(&best[yardOf(c)]); if (b == NONE) { textureStore(twine, c, vec4f(0)); return; }
  let m = markOf(b & ((1u << NAMES) - 1u)); let r = from_(c, m); var wide = m.wide;
  // Между частицами скорость меняется ровно, а сечение – как единица на скорость. За концом – остаток полушара, срезанного на двух третях радиуса (strand).
  if (m.ahead > 0) { wide = m.wide / sqrt(mix(1f, 1 / (m.next * m.next), clamp(r.w / m.ahead, 0f, 1f))); }
  else if (r.w > 0) { let whole = m.wide * 3 / sqrt(5f); let d = 2 * whole / 3 + r.w; wide = select(whole - d, sqrt(max(whole * whole - d * d, 0f)), d < whole); }
  textureStore(twine, c, vec4f(-r.xyz, wide) / field.size);
}
