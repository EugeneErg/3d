// Выпуклый многогранник в руках: взять с полки, отрезать плоскостью, взвесить, положить обратно. То же, что body/convex.ts, но для видеокарты.
const FACES = 12u; const RING = 12u; // больше нельзя: у программы в Safari 8 КБ своей памяти
struct Hull { faces: u32, out: array<vec4f, FACES>, size: array<u32, FACES>, ring: array<array<vec3f, RING>, FACES> }
var<private> whole: Hull; var<private> piece: Hull;
struct Bulk { volume: f32, middle: vec3f, spread: vec3f, skew: vec3f } // spread – ∫xx, ∫yy, ∫zz вокруг середины, skew – ∫xy, ∫xz, ∫yz
fn less(a: vec3f, b: vec3f) -> bool { if (a.x != b.x) { return a.x < b.x; } if (a.y != b.y) { return a.y < b.y; } return a.z < b.z; }
// Где ребро встречает плоскость. Порядок концов один и тот же для обеих граней, поэтому и точка у них одна до последнего знака.
fn meets(a: vec3f, b: vec3f, x: f32, y: f32) -> vec3f { if (less(a, b)) { return mix(a, b, x / (x - y)); } return mix(b, a, y / (y - x)); }
// Оставляет в piece ту часть whole, где side·(n·x – far) ≤ 0. Новая грань – последняя. false – плоскость мимо или граней стало слишком много.
fn slice(plane: vec4f, side: f32, slack: f32) -> bool {
  let n = plane.xyz * side; let far = plane.w * side; piece.faces = 0; var rim: array<vec3f, RING>; var rims = 0u;
  for (var f = 0u; f < whole.faces; f++) {
    var kept = 0u; let g = piece.faces; if (g + 1u >= FACES) { return false; }
    for (var k = 0u; k < whole.size[f]; k++) {
      let a = whole.ring[f][k]; let b = whole.ring[f][(k + 1u) % whole.size[f]]; var x = dot(n, a) - far; var y = dot(n, b) - far; if (abs(x) < slack) { x = 0; } if (abs(y) < slack) { y = 0; }
      if (x <= 0) { if (kept >= RING) { return false; } piece.ring[g][kept] = a; kept++; }
      var on = a; var is = x == 0; if ((x < 0 && y > 0) || (x > 0 && y < 0)) { on = meets(a, b, x, y); is = true; if (kept >= RING) { return false; } piece.ring[g][kept] = on; kept++; }
      if (is) { for (var j = 0u; j < rims; j++) { if (all(rim[j] == on)) { is = false; } } if (is) { if (rims >= RING) { return false; } rim[rims] = on; rims++; } }
    }
    if (kept > 2) { piece.out[g] = whole.out[f]; piece.size[g] = kept; piece.faces++; }
  }
  if (rims < 3 || piece.faces < 3) { return false; }
  // Точки разреза лежат на выпуклом круге: расставляем их по углу вокруг середины.
  var mid = vec3f(0); for (var k = 0u; k < rims; k++) { mid += rim[k] / f32(rims); } let u = aside(n); let v = cross(n, u); var turn: array<f32, RING>;
  for (var k = 0u; k < rims; k++) { let p = rim[k]; let t = atan2(dot(p - mid, v), dot(p - mid, u)); var j = k; for (; j > 0 && turn[j - 1u] > t; j--) { turn[j] = turn[j - 1u]; rim[j] = rim[j - 1u]; } turn[j] = t; rim[j] = p; }
  piece.out[piece.faces] = vec4f(n, far); piece.size[piece.faces] = rims; piece.ring[piece.faces] = rim; piece.faces++; return true;
}
fn aside(n: vec3f) -> vec3f { return normalize(cross(n, select(vec3f(1, 0, 0), vec3f(0, 1, 0), abs(n.x) > abs(n.y)))); }
// По граням точно: пирамиды с вершиной в одном углу (Mirtich, 1996, по памяти).
fn bulkOf() -> Bulk {
  let top = piece.ring[0][0]; var volume = 0f; var sum = vec3f(0); var own = vec3f(0); var mixed = vec3f(0);
  for (var f = 0u; f < piece.faces; f++) { let a = piece.ring[f][0] - top; for (var k = 1u; k + 1u < piece.size[f]; k++) {
    let b = piece.ring[f][k] - top; let c = piece.ring[f][k + 1u] - top; let v = dot(a, cross(b, c)) / 6; let s = a + b + c; volume += v; sum += v * s / 4;
    own += v / 20 * (s * s + a * a + b * b + c * c); mixed += v / 20 * (s.xxy * s.yzz + a.xxy * a.yzz + b.xxy * b.yzz + c.xxy * c.yzz);
  } }
  let off = sum / volume; return Bulk(volume, off + top, own - volume * off * off, mixed - volume * off.xxy * off.yzz);
}
// Обращённый момент инерции: xx, yy, zz и xy, xz, yz. mass – сколько весит единица spread.
fn easing(b: Bulk, dense: f32) -> array<vec3f, 2> {
  let size = b.spread.x + b.spread.y + b.spread.z; let s = b.spread / size; let m = b.skew / size; let a = s.yxx + s.zzy; let d = -m; // d.x = –xy, d.y = –xz, d.z = –yz
  let A = a.y * a.z - d.z * d.z; let D = d.y * d.z - d.x * a.z; let E = d.x * d.z - d.y * a.y; let det = a.x * A + d.x * D + d.y * E;
  return array<vec3f, 2>(vec3f(A, a.x * a.z - d.y * d.y, a.x * a.y - d.x * d.x) / (det * size * dense), vec3f(D, E, d.x * d.y - a.x * d.z) / (det * size * dense));
}
