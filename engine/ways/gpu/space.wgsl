// Частицам тонкого слоя тесно друг с другом. Сетка видит, сколько их в клетке, но не видит, как они в ней лежат: слой в клетку толщиной за минуты слипается в плоскость, и рядом с пустым столбиком оказывается набитый вдвое.
// Поэтому две ближе своего размера расходятся (Ando и Tsuruno, 2011). Размер – ребро кубика, который занимает частица: реже них лежать можно, теснее – нет.
// Каждая пара расходится поровну, и середина их масс стоит: само по себе это никуда воду не везёт.
// Только в слое: в глубокой воде толщину видит сетка, а расталкивание там – насос. У дна один из пары упирается, другой отходит вверх, и вода получает высоту даром: после взмаха она не затихала (26 мм/с вместо 0).
@group(0) @binding(2) var<storage, read_write> motion: array<vec4f>;
@group(0) @binding(3) var<storage, read_write> chain: array<atomic<i32>>; // на узел – последняя частица в клетке, считая с единицы; дальше на частицу – предыдущая в той же клетке и куда сдвинуться, по трём осям
@group(0) @binding(6) var<storage, read_write> mixes: array<Mix>;
@group(0) @binding(7) var<storage, read_write> sheet: array<vec2f>; // где лежит слой, см. lay
override task = 0; // 0 – стереть; 1 – кто в какой клетке; 2 – кто кого теснит; 3 – разошлись
const TOUCH = 12f; // больше стольких соседей вплотную к шару не приставить: при такой доле все вместе не перескочат
const FINELY = 1048576f; // дробность сдвига в клетке: складываем целыми, порядок частиц в клетке случаен
fn slot(p: u32) -> u32 { return (world.cells.x + 1) * (world.cells.y + 1) * (world.cells.z + 1) + p * 4; }
fn lies(p: u32) -> bool { return p < world.count && !left_(place[p]) && mixes[p].apart == 0 && mixes[p].jet == 0 && mixes[p].part > 0 && sheet[node(cellOf(place[p].xyz))].x > 0; }
// Совсем в одной точке – разойтись всё равно куда, лишь бы в разные стороны.
fn astray(p: u32, q: u32) -> vec3f { let low = min(p, q); let d = vec3f(chance(f32(low), 1u), chance(f32(low), 2u), chance(f32(low), 3u)) - 0.5; return normalize(d + vec3f(0, 1e-3, 0)) * select(-1f, 1f, p < q); }
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; if (task == 0) { if (p < slot(0)) { atomicStore(&chain[p], 0); } return; } if (!lies(p)) { return; } let own = slot(p); let x = place[p].xyz;
  if (task == 1) { let was = atomicExchange(&chain[node(cellOf(x))], i32(p) + 1); atomicStore(&chain[own], was); return; }
  if (task == 2) {
    let near = pow(world.rest, -1f / 3); let g = x / world.size; let b = vec3i(floor(g - 0.5)); var go = vec3i(0);
    for (var k = 0u; k < 8u; k++) {
      let c = b + vec3i(corner(k)); if (any(c < vec3i(0)) || any(c >= vec3i(world.cells))) { continue; }
      for (var q = atomicLoad(&chain[node(vec3u(c))]); q > 0; q = atomicLoad(&chain[slot(u32(q) - 1)])) {
        let o = u32(q) - 1; if (o == p) { continue; } let d = g - place[o].xyz / world.size; let l = length(d); if (l >= near) { continue; }
        go += vec3i(round(select(d / max(l, 1e-6), astray(p, o), l < 1e-5) * (near - l) / TOUCH * FINELY));
      }
    }
    for (var c = 0u; c < 3u; c++) { atomicStore(&chain[own + 1 + c], go[c]); } return;
  }
  let way = vec3f(f32(atomicLoad(&chain[own + 1])), f32(atomicLoad(&chain[own + 2])), f32(atomicLoad(&chain[own + 3]))) / FINELY * world.size; if (all(way == vec3f(0))) { return; }
  dodges = true; let to = settleAt(travel(x, way).at); place[p] = vec4f(to, place[p].w); if (left_(vec4f(to, 0))) { return; }
  for (var c = 0u; c < 3u; c++) { motion[p * 3u + c].x += dot(motion[p * 3u + c].yzw, to - x); } // на новом месте вода течёт чуть иначе, см. shift
}
