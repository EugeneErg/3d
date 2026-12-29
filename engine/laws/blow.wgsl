// Удар двух твёрдых тел: сила и отскок из жёсткости, твёрдости и формы места. Числа «упругость удара» у вещества нет.
// Сильнее твёрдости не нажать: место сминается, и объём смятого – энергия, делённая на твёрдость. Сила – твёрдость на площадь смятого.
const PI = 3.14159265;
struct Blow { force: f32, back: f32 } // наибольшая сила, Н, и какая доля скорости вернётся
// Смятое пятно площадью area отдаёт обратно только упругое, gives·F²/(E·√(area/π)): у лунки от шара gives = 3/10 (Johnson, 1985), у плоского штампа 1/4 (Sneddon, 1965), по памяти.
fn crushed(energy: f32, area: f32, gives: f32, soft: f32, both: f32) -> Blow { let force = soft * area; return Blow(force, min(1f, sqrt(gives * force * force / (both * sqrt(area / PI)) / energy))); }
fn stiffOf(stiff: vec2f) -> f32 { return stiff.x * stiff.y / (stiff.x + stiff.y); }
// Круглым местом радиуса round. energy – энергия сближения, Дж; stiff – E/(1 – ν²) каждого, dents – твёрдость каждого, Па.
fn roundBlow(energy: f32, round: f32, stiff: vec2f, dents: vec2f) -> Blow {
  let both = stiffOf(stiff); let soft = min(dents.x, dents.y);
  // Упругий удар (Герц): вся энергия в сжатии места. W = 8/15·E·√R·d^(5/2), F = 4/3·E·√R·d^(3/2).
  let d = pow(energy * 15 / (8 * both * sqrt(round)), 0.4); let springs = 4 / 3f * both * sqrt(round) * pow(d, 1.5);
  // Объём лунки π·a⁴/4R. Не дошло до твёрдости – вернётся всё.
  let c = crushed(energy, PI * sqrt(4 * round * energy / (PI * soft)), 0.3, soft, both); if (springs <= c.force) { return Blow(springs, 1f); } return c;
}
// Острым местом многогранника. Плашмя тела не падают: первым встаёт ребро длиной long; ноль – угол. И то и другое считаем прямым: клин 90°, V = d²·long, S = 2d·long; угол куба, V = √3/2·d³, S = 3√3/2·d².
fn sharpBlow(energy: f32, long: f32, stiff: vec2f, dents: vec2f) -> Blow {
  let soft = min(dents.x, dents.y); let v = energy / soft; let corner = 1.5 * sqrt(3f) * pow(v * 2 / sqrt(3f), 0.66667);
  return crushed(energy, max(corner, 2 * sqrt(v * long)), 0.25, soft, stiffOf(stiff));
}
// Сколько длится удар массы m с такой силой: полпериода груза на пружине. speed – скорость сближения, light – обратная масса обоих у места удара.
fn lastsOf(force: f32, speed: f32, light: f32) -> f32 { return PI * speed / (light * force); }
// Насколько легко прогнуть тело толщиной thick, м/с на ньютон: удар расходится по нему изгибной волной, пластина отвечает силой 8·√(ρ·h·D) на скорость (Zener, 1941, по памяти). dense – кг/м³.
fn sways(thick: f32, dense: f32, stiff: f32) -> f32 { return 1 / (8 * thick * thick * sqrt(dense * stiff / 12)); }
// Что ушло в дрожь, назад не вернётся: пружина места стоит подряд с гасителем. slack – сумма sways обоих, м/с на ньютон. Меньше и отскок, и сама сила.
fn quivered(b: Blow, speed: f32, slack: f32) -> Blow {
  let z = b.force * slack / (2 * speed); let w = max(sqrt(abs(1 - z * z)), 0.001);
  if (z < 1) { return Blow(b.force * exp(-z / w * atan2(w, z)), b.back * exp(-PI * z / w)); } return Blow(b.force * exp(-z / w * atanh(min(w / z, 0.999999))), 0f);
}
