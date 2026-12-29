// Что происходит в сечении тела: сила и момент половины на половину, а из них – самое сильное растяжение и запасённая энергия.
struct Section { area: f32, xx: f32, yy: f32, xy: f32 } // площадь, м², и её вторые моменты вокруг своей середины, м⁴
// pull – сила поперёк сечения (растягивает – плюс), slide – вдоль; bend – момент вокруг осей сечения x и y, twist – кручение; far – как далеко его края.
fn slope(s: Section, bend: vec2f) -> vec2f { let det = s.xx * s.yy - s.xy * s.xy; return vec2f(-bend.y * s.yy - bend.x * s.xy, bend.x * s.xx + bend.y * s.xy) / det; }
fn joulesOf(s: Section, g: vec2f, pull: f32, slide: f32, stiff: f32) -> f32 { return (pull * pull / s.area + g.x * g.x * s.xx + 2 * g.x * g.y * s.xy + g.y * g.y * s.yy + 3 * slide * slide / s.area) / (2 * stiff); }
fn outer(a: vec3f, b: vec3f) -> mat3x3f { return mat3x3f(a * b.x, a * b.y, a * b.z); }
// Куда тянет сильнее всего и насколько, Па: наибольшее собственное число напряжения s и его направление. n – что ответить, когда во все стороны тянет одинаково.
fn stretch(s: mat3x3f, n: vec3f) -> vec4f {
  let mean = (s[0].x + s[1].y + s[2].z) / 3; let one = mat3x3f(1, 0, 0, 0, 1, 0, 0, 0, 1); let d = s - mean * one; let size = sqrt((dot(d[0], d[0]) + dot(d[1], d[1]) + dot(d[2], d[2])) / 6);
  if (size <= 1e-6 * abs(mean) || size == 0) { return vec4f(n, mean); }
  let e = d * (1 / size); let top = 2 * cos(acos(clamp(determinant(e) / 2, -1f, 1f)) / 3); let m = e - top * one;
  // Направление поперёк всех столбцов m: из трёх произведений берём самое длинное, у него меньше всего ошибка.
  let a = cross(m[0], m[1]); let b = cross(m[1], m[2]); let c = cross(m[2], m[0]); var v = a; if (dot(b, b) > dot(v, v)) { v = b; } if (dot(c, c) > dot(v, v)) { v = c; }
  let l = length(v); return vec4f(select(n, v / l, l > 1e-4), mean + size * top);
}
// Во сколько раз тело прочнее при таком ударе: трещины подрастают и под нагрузкой меньше предельной, а на это нужно время. Пробу на прочность держат секунды.
// tires – показатель усталости n: время до излома падает как сила в степени n. Удар полуволной равен ровной нагрузке в √(2/πn) его длины.
const TESTED = 2f;
fn sudden(lasts: f32, tires: f32) -> f32 { return pow(max(TESTED / (lasts * sqrt(2 / (PI * tires))), 1f), 1 / tires); }
// Быстрая трещина съедает всё, что освобождает, пока этого не наберётся на две: тогда она раздваивается. Порог – напряжение у кончика в 3,4 раза выше вязкости, по энергии в 11 раз.
const FORKS = 11f;
