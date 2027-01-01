// Из чего жидкость в каждой клетке: сколько красного, зелёного и синего гасит и сколько рассеивает метр её смеси и как она гнёт свет. Закон Бугера: доли складываются.
struct Field { cells: vec3u, size: f32, dust: f32, density: f32, count: u32, fine: u32 }
struct Sips { clear: vec4f, murk: vec4f } // гасит и гнёт; рассеивает
struct Kinds { each: array<Sips, 8>, usual: Sips } // по номеру вещества; usual – там, где жидкости нет и рядом
@group(0) @binding(0) var<uniform> field: Field;
@group(0) @binding(1) var<uniform> kinds: Kinds;
@group(0) @binding(2) var<storage, read_write> sums: array<atomic<i32>>;
@group(0) @binding(3) var<storage, read> place: array<vec4f>;
@group(0) @binding(4) var<storage, read> mixes: array<f32>;
@group(0) @binding(5) var brew: texture_storage_3d<rgba16float, write>;
@group(0) @binding(7) var murk: texture_storage_3d<rgba16float, write>;
@group(0) @binding(6) var<storage, read> nearest: array<u32>; // чья отметка струи ближе, см. twine
const ROW_ = 8u; const FINELY = 256f; const MOST = 16000f;
fn at(c: vec3u) -> u32 { return (c.x + field.cells.x * (c.y + field.cells.y * c.z)) * ROW_; }
fn madeOf(p: u32) -> Sips { var all = 0f; var v = vec4f(0); var s = vec4f(0); for (var k = 0u; k < 8u; k++) { let kg = max(mixes[p * MIX + k], 0f); all += kg; v += kg * kinds.each[k].clear; s += kg * kinds.each[k].murk; } return Sips(min(v / max(all, 1e-30), vec4f(MOST)), min(s / max(all, 1e-30), vec4f(MOST))); }
@compute @workgroup_size(64) fn pour(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; if (p >= field.count || left_(place[p]) || mixes[p * MIX + RIDES] > 0) { return; }
  let v = madeOf(p); if (v.clear.w <= 0) { return; } // Частица красит восемь ближних клеток, а не одну: иначе граница двух жидкостей идёт кубиками.
  let g = place[p].xyz / field.size - 0.5; let b = floor(g); let f = g - b;
  for (var n = 0; n < 8; n++) {
    let o = vec3i(n & 1, (n >> 1) & 1, n >> 2); let q = vec3i(b) + o; if (any(q < vec3i(0)) || any(q >= vec3i(field.cells))) { continue; }
    let w3 = mix(1 - f, f, vec3f(o)); let w = w3.x * w3.y * w3.z * FINELY; let i = at(vec3u(q)); atomicAdd(&sums[i], i32(w));
    for (var a = 0u; a < 4u; a++) { atomicAdd(&sums[i + 1u + a], i32(v.clear[a] * w)); } for (var a = 0u; a < 3u; a++) { atomicAdd(&sums[i + 5u + a], i32(v.murk[a] * w)); }
  }
}
@compute @workgroup_size(4, 4, 4) fn wipe(@builtin(global_invocation_id) c: vec3u) { if (any(c >= field.cells)) { return; } for (var k = 0u; k < ROW_; k++) { atomicStore(&sums[at(c) + k], 0); } }
fn sum(c: vec3u) -> array<f32, 8> { var s: array<f32, 8>; for (var k = 0u; k < ROW_; k++) { s[k] = f32(atomicLoad(&sums[at(c) + k])); } return s; }
@compute @workgroup_size(4, 4, 4) fn settle(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= field.cells)) { return; }
  // Поверхность бывает и в клетке без частиц: туда продолжаем соседей.
  var v = Sips(); var n = 0f; let own = atomicLoad(&sums[at(c)]) > 0;
  for (var k = 0; k < 27; k++) {
    let q = vec3i(c) + vec3i(k % 3, (k / 3) % 3, k / 9) - 1; if ((own && any(q != vec3i(c))) || any(q < vec3i(0)) || any(q >= vec3i(field.cells))) { continue; }
    let s = sum(vec3u(q)); n += s[0]; v.clear += vec4f(s[1], s[2], s[3], s[4]); v.murk += vec4f(s[5], s[6], s[7], 0);
  }
  // В нити между частицами – то же, что в ближайшей её частице. В сцене с одной жидкостью полка в одну клетку.
  let b = select(0xffffffffu, nearest[c.x + field.cells.x * (c.y + field.cells.y * c.z)], n == 0); if (b != 0xffffffffu) { v = madeOf(b & 0xfffffu); n = 1; }
  textureStore(brew, c, select(kinds.usual.clear, v.clear / max(n, 1f), n > 0)); textureStore(murk, c, select(kinds.usual.murk, v.murk / max(n, 1f), n > 0));
}
