// Удар двух твёрдых тел: сила и отскок из жёсткости, твёрдости и округлости места. Числа «упругость удара» у вещества нет.
const PI = 3.14159265;
struct Blow { force: f32, back: f32 } // наибольшая сила, Н, и какая доля скорости вернётся
// energy – энергия сближения, Дж; round – радиус места, м; stiff – E/(1 – ν²) каждого, dents – твёрдость каждого, Па.
fn blowOf(energy: f32, round: f32, stiff: vec2f, dents: vec2f) -> Blow {
  let both = stiff.x * stiff.y / (stiff.x + stiff.y); let soft = min(dents.x, dents.y);
  // Упругий удар (Герц): вся энергия в сжатии места. W = 8/15·E·√R·d^(5/2), F = 4/3·E·√R·d^(3/2).
  let d = pow(energy * 15 / (8 * both * sqrt(round)), 0.4); let springs = 4 / 3f * both * sqrt(round) * pow(d, 1.5);
  // Сильнее твёрдости не нажать: место сминается в лунку, объём лунки π·a⁴/4R, работа – объём на твёрдость.
  let a = pow(4 * round * energy / (PI * soft), 0.25); let crushed = PI * a * a * soft;
  // Возвращается только упругая часть: 3F²/(10·a·E) (Johnson, 1985, гл. 11, по памяти).
  return Blow(min(springs, crushed), min(1f, sqrt(3 * crushed * crushed / (10 * a * both) / energy)));
}
