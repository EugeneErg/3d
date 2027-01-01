const HOP = 0.25; // когда частицу двигают сверх течения, за шаг – не дальше этой доли клетки
// Частица едет и упирается в стенки. Одно место на всех, кто её двигает.
@group(0) @binding(1) var<storage, read_write> place: array<vec4f>;
@group(0) @binding(8) var<storage, read_write> room: array<vec4f>;
// Жидкость не едет и внутрь куска: быстрая капля проскакивала бы его насквозь за шаг. Толчок куску она отдаст давлением, когда ляжет рядом, поэтому помечаем двойкой.
var<private> dodges = false; const FULL_ = 0.75; // занято столько – там уже середина куска, а не край
fn shut(i: u32) -> bool { return dodges && room[i].x == 0 && room[i].w < DRY - FULL_; }
struct Trip { at: vec3f, hit: vec3u }
fn travel(start: vec3f, way: vec3f) -> Trip {
  var t = Trip(start, vec3u(0));
  let top = vec3f(world.cells) * world.size; let gap = world.size * 0.02;
  let parts = min(1u + u32(length(way) / world.size * 2), 8u);
  let hop = way / f32(parts);
  for (var c = 0u; c < 3u; c++) {
    for (var k = 0u; k < parts; k++) {
      let was = t.at[c]; t.at[c] += hop[c];
      let to = node(cellOf(t.at)); let wall = room[to].x; let piece_ = shut(to); let out = wall != 2 && (t.at[c] < gap || t.at[c] > top[c] - gap); // за открытым краем мира стенки нет
      if (out || wall == 1 || (wall == 2 && world.mesh > 0) || piece_) {
        // Останавливается у самой грани клетки, а не там, где застал шаг.
        let edge = select(floor(was / world.size) * world.size + gap, (floor(was / world.size) + 1) * world.size - gap, hop[c] > 0);
        t.at[c] = clamp(edge, gap, top[c] - gap); t.hit[c] = select(1u, 2u, piece_); break;
      }
    }
  }
  return t;
}
// За краем мира частицы больше нет: её уносит далеко, а массу снимает count.
fn settleAt(x: vec3f) -> vec3f { return select(x, vec3f(0, GONE, 0), room[node(cellOf(x))].x == 2); }
