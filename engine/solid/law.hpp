// Один закон на всё твёрдое: пружинит, а дойдя до предела, течёт. Разрыв – в joint.hpp, теми же числами. О блоках и о том, кто давит, не знает.
#pragma once
#include "matter.hpp"
namespace law {
D power(D x, D y);  // степень; даёт тот, кто собирает

struct Inside { M3 slack = one(); D flowed = 0, pores = 0, wide = 0, run = 0; bool tip = false, loose = false; D folded[families] = {}; };  // wide – размер блока, м; run – его длина вдоль волокон; tip – рядом уже готовая трещина; loose – отдельный обломок
  // что вещество помнит: обратная мера того, как утекла его форма; сколько всего утекло; насколько выросли поры
// Как напряжение изменится от малого добавочного растяжения (Simo): swells – на объём, shears – на форму, yields – насколько мягче вдоль way: течёт – мягче, цепи у предела – жёстче. Па.
struct Slope {
  D swells = 0, shears = 0, yields = 0; M3 way;
  struct Thread { V way; D stiff = 0; } thread[families];  // волокна: куда смотрят сейчас, единица, и насколько жёстки
  M3 operator()(const M3& more) const {  // more – добавка растяжения в нынешних осях
    M3 e = (more + flip(more)) * D(0.5);
    const D even = (e.a[0][0] + e.a[1][1] + e.a[2][2]) / 3, along = yields * dot(way, e); const M3 all = e;
    for (int i = 0; i < 3; i++) e.a[i][i] -= even;
    e = e * shears - way * along;
    for (int i = 0; i < 3; i++) e.a[i][i] += 3 * swells * even;
    for (const Thread& t : thread) if (t.stiff != 0) add(e, t.way, t.way, t.stiff * dot(t.way, all * t.way));
    return e;
  }
};
struct Reply { M3 stress; Slope slope; D lost = 0, stiffer = 1; bool flows = false; D spare = 0; };  // Kirchhoff, Па; Дж/м³ ушло в тепло; во сколько раз жёстче, чем в покое

// Чистый сдвиг пор не раздувает, но вытягивает и сливает их боками (Nahshon и Hutchinson, 2008): столько прибавляет он на единицу течения.
// Из двух опытов на мягкой стали SS275 (Cho и др., 2021): рвётся, утёкши на 1,1739 при T = 0,4588 и на 0,8709 при T = 0,0532 (сдвиг) – поры в обоих выросли одинаково. У Nahshon и Hutchinson для DH36 вышло бы 2,2. У свинца не измерено – долг.
constexpr D smears = 1.1739 * swelling(0.4588) / 0.8709 - swelling(0.0532);
constexpr D allround = 1.5;  // среднее растяжение к пределу, до которого верен рост пор (Johnson и Cook, 1985, по памяти)
inline D rushed(const Matter& m, D rate) { return m.rushes > 0 ? power((1 + rate / unhurried) / 2, m.rushes) : 1; }  // во сколько раз крепче, чем на лабораторной скорости: там – ровно 1
inline D intact(const Matter& m, D flowed) { return most(m.stays, 1 - (1 - m.stays) * flowed / m.grinds); }  // какая доля сцепления осталась: зёрна сдвинулись – держит только трение
inline D hardened(const Matter& m, D flowed) { return m.firm * power(1 + flowed * m.hardens, m.power); }
// held – то, что крепнет от спешки: предел, а у решёток с shares = 1 и упрочнение.
inline D held(const Matter& m, D hard) { return m.firm + m.shares * (hard - m.firm); }
inline D worked(const Matter& m, D flowed) { const D hard = hardened(m, flowed); return (hard + held(m, hard) * (rushed(m, 0) - 1)) * intact(m, flowed); }  // предел без давления: упрочнён течением или им же раскрошен
inline D holds(const Matter& m, D worked, D leans, D press) { return most(worked + leans * press, D(0.01) * m.firm); }
// Поры слились – блок пересекает трещина: истратив её работу, он держит одним трением. Какая доля вещества в нём ещё цела (полоса трещины, Bažant и Oh, 1983). Сверх m.pores поры считают эту работу.
inline D uncut(const Matter& m, const Inside& in) { return most(0, least(1, 2 - in.pores / m.pores)); }
// Сколько прочности на разрыв оставило течение: поры слились – ничего, зёрна сдвинулись – сколько осталось сцепления.
inline D sound(const Matter& m, const Inside& in) { return in.pores < m.pores ? intact(m, in.flowed) : 0; }

// Сколько упругости запасено, Дж/м³ (Gent). Для счёта не нужно, только для баланса, поэтому отдельно и с двойной точностью.
inline double stored(const Matter& m, const M3& f, const Inside& in) {
  double b[3][3] = {}, sum = 0, j = 0;
  for (int i = 0; i < 3; i++) for (int k = 0; k < 3; k++) for (int u = 0; u < 3; u++) for (int w = 0; w < 3; w++) b[i][k] += double(f.a[i][u]) * in.slack.a[u][w] * f.a[k][w];
  auto size = [](auto& a) { double d = 0; for (int i = 0; i < 3; i++) { const int u = (i + 1) % 3, w = (i + 2) % 3; d += double(a[0][i]) * (double(a[1][u]) * a[2][w] - double(a[1][w]) * a[2][u]); } return d; };
  for (int i = 0; i < 3; i++) sum += b[i][i];
  j = size(f.a) - 1;
  const double even = __builtin_exp(-__builtin_log(size(b)) / 3), far = sum * even - 3, x = far / m.reach < 0.999 ? far / m.reach : 0.999;
  return m.shear / 2 * far * (x < 1e-4 ? 1 + x / 2 : -__builtin_log(1 - x) / x) + m.bulk / 2 * (j + j * j / 2 - __builtin_log(1 + j));
}

// f – как растянут и повёрнут блок. Упругость – Gent (у малых растяжений – обычный закон Гука), течение – Simo, 1988: форма упругой части сжимается к предельной.
// now – предел сейчас, worked(m, in.flowed): степень дорога, её помнит тот, кто спрашивает.
// passed – сколько секунд прошло с прошлого раза: отсюда скорость течения.
inline Reply ask(const Matter& m, const M3& f, Inside& in, D now, D passed) {
  Reply r;
  const D j = det(f), even = 1 / power(j, D(2) / 3);
  M3 dev = f * in.slack * flip(f) * even;
  D sum = 0;
  for (int i = 0; i < 3; i++) sum += dev.a[i][i];
  for (int i = 0; i < 3; i++) dev.a[i][i] -= sum / 3;
  const D size = root(dot(dev, dev)), third = root(D(2) / 3);
  const D mu = m.shear * m.reach / most(m.reach - (sum - 3), D(1e-3) * m.reach), press = -m.bulk * (j * j - 1) / 2;
  r.stiffer = mu / m.shear;  // цепи у предела
  r.slope.swells = m.bulk * j * j; r.slope.shears = 2 * mu * sum / 3;
  if (size > 0) r.slope.way = dev * (1 / size), r.slope.yields = -2 * mu * size * size / most(m.reach - (sum - 3), D(1e-3) * m.reach);  // чем дальше вытянуты цепи, тем они жёстче
  const D whole = uncut(m, in), leans = whole < 1 ? m.leans + (1 - whole) * most(0, leansOf(m.rubs) - m.leans) : m.leans; now *= whole;
  if (mu * size > third * holds(m, now, leans, press)) {
    // Предел растёт с течением и со спешкой: Newton по утёкшему, пока не сойдётся до десятитысячной предела. Точность.
    const D stiff = 2 * mu * sum / 3;
    D slip = most(mu * size - third * holds(m, now, leans, press), 0) / stiff, limit = now, rise = stiff; const D holdfast = intact(m, in.flowed) * whole;  // сцепление – каким было: оно падает быстрее, чем пружинит вещество, и внутри шага его не найти
    for (int k = 0; k < 12; k++) {
      const D flowed = in.flowed + third * slip;
      const D rate = third * slip / passed;
      const D hard = hardened(m, flowed), quick = rushed(m, rate), keen = held(m, hard);
      limit = (hard + keen * (quick - 1)) * holdfast;
      const D wrong = mu * size - stiff * slip - third * holds(m, limit, leans, press), slope = stiff + third * third * holdfast * (hard * (1 + m.shares * (quick - 1)) * m.power * m.hardens / (1 + flowed * m.hardens) + keen * quick * m.rushes / (passed * (unhurried + rate)));
      rise = slope;
      if ((wrong < 0 ? -wrong : wrong) < D(1e-4) * third * limit) break;
      const D next = slip + wrong / slope; slip = next > 0 ? next : slip / 10;  // у нуля спешка меняет предел круто, и касательная проскакивает
    }
    const D keep = most(1 - stiff * slip / (mu * size), 0);
    in.flowed += third * slip;
    // Растянутое со всех сторон рвётся раньше, но поры не успевают за волной: сильнее allround их рост не считаем, там рвёт откольная прочность tears.
    // Поры растут. Сжатое – закрывает их (так считает и CVGM, Kanvinde и Deierlein).
    // Без растяжения поры не растут, сжатые закрываются так же, как росли (Rice и Tracey, точная форма – sinh, а не её хвост exp).
    const D pulled = least(allround, most(-allround, -press / (mu * size * keep * root(D(1.5)) + D(1e-6) * m.shear)));
    const D swell = power(D(exact::exp(1)), D(1.5) * pulled), twist = D(3 * exact::root(6)) * det(dev) / (size * size * size);  // twist – 1 при растяжении и сжатии, 0 при чистом сдвиге (Lode)
    const D grown = third * slip * (swell - 1 / swell + smears * most(0, 1 - twist * twist)); const bool grows = grown > 0;
    const bool cut = in.pores >= m.pores; if (!cut) in.pores = most(0, in.pores + grown);
    r.slope.way = dev * (1 / size); r.slope.shears = stiff * keep; r.slope.yields = stiff * (keep - 1 + stiff / rise);
    dev = dev * keep;
    // Течение не меняет объёма: средняя часть такая, чтобы определитель остался единицей. Без этого запас упругости не убывал бы.
    const D bent = dot(dev, dev) / 2, last = det(dev);
    D mean = 1;
    for (int k = 0; k < 4; k++) mean -= (mean * mean * mean - bent * mean + last - 1) / (3 * mean * mean - bent);
    M3 left = dev;
    for (int i = 0; i < 3; i++) left.a[i][i] += mean;
    const M3 back = inverse(f);
    in.slack = back * left * flip(back) * (1 / even);
    r.lost = mu * size * keep * slip; r.flows = true;  // работа течения: оставшееся напряжение на утёкшее. Не весь перескок за предел: он зависит от шага
    // У вершины трещины порваться легче: хватит, чтобы течение истратило работу трещины на каждый её квадратный метр (J Райса, 1968). Там, где поры закрываются, – не раскрывается.
    if (cut || (grows && in.tip)) in.pores += m.pores * least(1, r.lost * in.wide / m.price);
  }
  if (!r.flows) r.spare = (third * holds(m, now, leans, press) - mu * size) / root(D(2));
  // Где предел растёт с давлением, сжатие вдоль течения встречает и объём, и трение; форма там уже не пружинит.
  if (r.flows) r.stiffer = most(r.stiffer, m.bulk * j * j * (1 + D(2) / 3 * leans) / (m.bulk + 4 * m.shear / 3));
  r.stress = dev * mu;
  for (int i = 0; i < 3; i++) r.stress.a[i][i] -= press;
  return r;
}
// Волокна добавляют к ответу своё. along – куда смотрит каждое семейство в покое, единицы.
inline void weave(const Matter& m, const V* along, const M3& f, Inside& in, Reply& r) {
  for (int k = 0; k < families; k++) if (m.strands[k].stiff > 0) {
    const V now = f * along[k]; const D far = len(now); const V way = now * (1 / far);
    // Скольжение вдоль волокон тратит свою работу и раскрытия не ждёт: поперёк клетки сминаются, а вдоль волокна расходятся. Последнюю часть этой работы забирает сама трещина (ask).
    if (r.flows && m.strands[k].slips > 0 && in.pores < m.pores) { const V side = r.slope.way * way; const D c = dot(side, way); in.pores += m.pores * least(1, r.lost * 2 * (dot(side, side) - c * c) * in.wide / (m.strands[k].slips - m.price)); }
    const Tug t = tug(m.strands[k], D(__builtin_log(far)), in.folded[k], in.run);
    add(r.stress, way, way, t.pull); r.slope.thread[k] = {way, t.follows - 2 * t.pull}; r.lost += t.lost;
  }
}
inline double woven(const Matter& m, const V* along, const M3& f, const Inside& in) {
  double all = 0; for (int k = 0; k < families; k++) if (m.strands[k].stiff > 0) all += stored(m.strands[k], D(__builtin_log(len(f * along[k]))), in.folded[k]);
  return all;
}
// Что добавляют площадке волокна, которые через неё проходят: Па и Дж/м². Держат они только вдоль себя, поэтому важно и сколько их на площадке (n), и насколько вдоль них её тянут (pulls): поперёк волокна не рвутся, а раздвигаются.
struct Bridge { D tears = 0, price = 0; };
inline Bridge bridged(const Matter& m, const Slope& now, V n, V pulls) {
  Bridge b; const D all = len(pulls); if (all <= 0) return b;
  for (int k = 0; k < families; k++) if (m.strands[k].stiff > 0) { D c = dot(n, now.thread[k].way) * dot(pulls, now.thread[k].way) / all; if (c < 0) c = -c; b.tears += m.strands[k].tears * c; b.price += m.strands[k].price * c; }
  return b;
}
// Сколько волокон режет площадка с такой нормалью: доля каждого семейства – cos² угла между ними. what – что складываем.
inline D cut(const Matter& m, const V* along, V normal, D Strands::*what) { D all = 0; for (int k = 0; k < families; k++) { const D c = dot(normal, along[k]); all += m.strands[k].*what * c * c; } return all; }
inline D young(const Matter& m) { return 9 * m.bulk * m.shear / (3 * m.bulk + m.shear); }  // модуль Юнга
// На какой длине напряжение должно дойти до прочности, чтобы трещина пошла, м: 2/π · (вязкость / прочность)², а вязкость² – модуль поперёк площадки на работу (Taylor, 2007; Irwin, 1957).
inline D critical(const Matter& m, const V* along, V normal, const Bridge& b) { const D holds = m.tears + b.tears; return D(2 / 3.14159265) * (young(m) + cut(m, along, normal, &Strands::stiff)) * (m.price + b.price) / (holds * holds); }
// Длина, на которой трещина набирает полную работу, м (Hillerborg, 1976): слабое место мельче неё само тело не рвёт, поэтому и прочность меняется от места к месту не чаще.
inline D zone(const Matter& m) { return young(m) * m.price / (m.tears * m.tears); }
// Прочность места (Weibull): среднее – для образца 100 см³, у меньшего объёма слабых мест меньше. Зона крупнее самого образца – он весь одно место, и измерено именно оно. luck – случай, от 0 до 1.
inline D strengthOf(const Matter& m, D volume, D luck) { const D z = zone(m); return m.tears * power(-__builtin_log(luck) * D(1e-4) / most(volume, least(z * z * z, D(1e-4))), 1 / m.spread); }
// Работа до разрыва на растяжение, Дж/м³: сперва пружинит до предела или до разрыва, потом течёт, пока поры не сольются.
inline D stretching(const Matter& m) {
  const D top = least(m.tears, m.firm);
  // Ищем удлинение, а не длину: у камня оно в десятитысячных, и рядом с единицей обычная точность его теряла – работа выходила ноль.
  D low = 0, high = root(m.reach + 3) - 1;
  auto far = [&](D e) { return least(e * e * (e + 3) / ((1 + e) * m.reach), D(0.999)); };
  for (int k = 0; k < 40; k++) { const D e = (low + high) / 2; (m.shear / (1 - far(e)) * e * (3 + 3 * e + e * e) / (1 + e) < top ? low : high) = e; }
  const D x = far(low), springs = m.shear / 2 * m.reach * (x < D(1e-3) ? x : D(-__builtin_log(1 - x)));
  if (m.firm > m.tears) return springs;
  const D flowed = m.pores / D(swelling(1. / 3));  // при простом растяжении T = 1/3
  return springs + (m.hardens > 0 ? m.firm * (power(1 + m.hardens * flowed, 1 + m.power) - 1) / (m.hardens * (1 + m.power)) : m.firm * flowed);
}
// Сцепление: с какой силой сопротивляется сдвигу несжатое место, Па. Выводится из измеренного сжатия столбика.
inline D cohesion(const Matter& m) {
  if (m.clings > 0) { const D pulls = m.rubs * m.tears; return (m.clings * m.clings + pulls * pulls) / (2 * pulls); }  // измерен сдвиг без сжатия: кривая Grasp проходит через него, а её сцепление – выше
  const D side = (3 + 2 * m.leans) / (3 - m.leans), crushed = m.firm * (side + 2) / 3, a = 2 * (1 + m.rubs * m.rubs) * m.tears, b = crushed + a, pulls = m.rubs * m.tears;
  return most(m.tears, (b - root(b * b - crushed * crushed - 2 * a * pulls * m.rubs)) / (2 * m.rubs));  // круг Мора сжатого столбика касается кривой Grasp; у металла сжатие кончается течением, и сцепление не меньше прочности
}
// Сколько Дж нужно, чтобы кусок лопнул, упёршись боком: удар прижимает его по Герцу, а сжатый с двух сторон рвётся поперёк, когда 2,8 · сила / (π · поперечник²) дойдёт до прочности (Hiramatsu и Oka, 1966).
// Кусок считаем шаром, опору – таким же веществом. Почти вся энергия уходит в упругость у пятна, поэтому её нужно в десятки раз больше, чем запасла бы сама прочность. Проверка: гнейс, 1 см, – 47 Дж/кг, измерено 56 (Tavares и King).
// Твёрдость: с какой силой на площадь вещество под пятном ещё держит, Па. Клин выдавливает его вбок, и чем больше трение внутри, тем труднее (Prandtl, 1921). По нашим числам: гранит 2, стекло 7 ГПа, лёд 36 МПа.
inline D hardness(const Matter& m) {
  const D side = (3 + 2 * m.leans) / (3 - m.leans), slope = most((side - 1) / (2 * root(side)), D(1e-3)), clings = m.firm * (side + 2) / (6 * root(side));  // tan²(45° + φ/2), tan φ, сцепление
  return clings * (side * power(D(exact::exp(1)), D(3.14159265) * slope) - 1) / slope;
}
inline D pinching(const Matter& m, D volume) {
  const D wide = power(6 * volume / D(3.14159265), D(1) / 3), force = strengthOf(m, volume, D(0.5)) * D(3.14159265) * wide * wide / D(2.8);
  const D stiff = young(m), poisson = stiff / (2 * m.shear) - 1, firm = stiff / (1 - poisson * poisson) / 2 * D(4) / 3 * root(wide / 2);  // сила = firm · вмятина^1,5
  const D crushes = force * force / (2 * D(3.14159265) * wide * hardness(m));  // не выдержало пятно – кусок мнётся в нём и тратит работу там: сила = твёрдость · π · поперечник · вмятина
  if (power(force / firm, D(2) / 3) > wide / 2) return 0;  // вмято до середины: это уже не пятно, а всё тело – его работу считает stretching
  return most(crushes, D(0.4) * power(force, D(5) / 3) / power(firm, D(2) / 3));
}
// Сколько Дж расколют кусок такого объёма. Измерено на кусках – берём измеренное, мелкое крепче на килограмм; нет – из кривой растяжения.
inline D cracking(const Matter& m, D volume) {
  if (m.breaks <= 0) return most(stretching(m) * volume, pinching(m, volume));
  return m.breaks * m.density * volume * (1 + power(m.weak / power(volume, D(1) / 3), m.steep));
}
// Медленнее этого удар кусок не расколет: напряжение изгиба не больше √3 · плотность · звук · скорость (Hunt, 1960, по памяти), и отражённая волна его удваивает. Иначе каждое касание лежащего осколка считалось бы ударом.
inline D splits(const Matter& m) { return m.tears / (2 * D(exact::root(3)) * root(young(m) * m.density)); }
// Останется ли от удара с такой энергией и скоростью след, который видно: вмятина больше кубика 5 мм (объём – энергия на твёрдость, три предела) или упругий прогиб больше процента, или расколется.
// Мельче этого тело считаем жёстким. Точность, а не выбор вещества.
inline bool marks(const Matter& m, D energy, D volume, D speed = PLENTY) { return energy > 3 * m.firm * D(1.25e-7) || energy > (m.shear + m.shear / 2) * volume * D(1e-4) || (speed > splits(m) && energy > cracking(m, volume)); }
}
