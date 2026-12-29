// Что происходит в сечении тела: сила и момент половины на половину, а из них – самое сильное растяжение и запасённая энергия.
struct Section { area: f32, xx: f32, yy: f32, xy: f32 } // площадь, м², и её вторые моменты вокруг своей середины, м⁴
struct Strain { most: f32, joules: f32 } // Па; Дж на метр длины
// pull – сила поперёк сечения (растягивает – плюс), slide – вдоль; bend – момент вокруг осей сечения x и y, twist – кручение; far – как далеко его края.
fn slope(s: Section, bend: vec2f) -> vec2f { let det = s.xx * s.yy - s.xy * s.xy; return vec2f(-bend.y * s.yy - bend.x * s.xy, bend.x * s.xx + bend.y * s.xy) / det; }
fn joulesOf(s: Section, g: vec2f, pull: f32, slide: f32, stiff: f32) -> f32 { return (pull * pull / s.area + g.x * g.x * s.xx + 2 * g.x * g.y * s.xy + g.y * g.y * s.yy + 3 * slide * slide / s.area) / (2 * stiff); }
// Главное растягивающее напряжение там, где вдоль тянет along, а поперёк сдвигает aside.
fn mostOf(along: f32, aside: f32) -> f32 { return along / 2 + sqrt(along * along / 4 + aside * aside); }
// Во сколько раз тело прочнее при таком ударе: трещины подрастают и под нагрузкой меньше предельной, а на это нужно время. Пробу на прочность держат секунды.
// tires – показатель усталости n: время до излома падает как сила в степени n. Удар полуволной равен ровной нагрузке в √(2/πn) его длины.
const TESTED = 2f; const PI_ = 3.14159265;
fn sudden(lasts: f32, tires: f32) -> f32 { return pow(max(TESTED / (lasts * sqrt(2 / (PI_ * tires))), 1f), 1 / tires); }
// Быстрая трещина съедает всё, что освобождает, пока этого не наберётся на две: тогда она раздваивается. Порог – напряжение у кончика в 3,4 раза выше вязкости, по энергии в 11 раз.
const FORKS = 11f;
