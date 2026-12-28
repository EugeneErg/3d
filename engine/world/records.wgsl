// Сколько чисел в каждой записи и где в ней что. Единственное место: отсюда берут и ядро, и картинка, и страница (records.ts).
const MIX = 12u; const FORM = 9u; const KIN = 10u; const PART = 11u; // смесь частицы: восемь веществ, тепло; FORM – держит ли форму, KIN – какого она куска
const PILE = 24u;                                      // накопитель на клетку: сначала от частиц (SHED…), потом объёмам газа (pockets)
const SHED = 0u; const LOAD = 3u; const FIRMS = 6u; const MARKS = 7u; const LIQUIDS = 8u; const ROOMS = 9u; // толчок и масса на гранях, объём кусков, сколько частиц, масса и объём текучего
const WIDTH = 20u; const COUNT = 0u;                   // твёрдое на клетку: сколько здесь частиц, держащих форму; дальше – чьи они (hull)
const BODIES = 4096u; const ROW = 224u;               // таблица кусков, лежит следом: сколько их помещается и сколько чисел у каждого
const PAGE = 72u; const PARTS = 4096f;                                      // страница книги на клетку; PARTS – дробность доли частицы в ней
const CELL = 36u;                                      // три смеси клетки: тело, плёнка, крупинки
const YARD = 11u;                                      // картинке на клетку: есть ли тонкая поверхность, частиц, их места (3) и произведения мест (6)
// Та же запись PILE у корня объёма газа: место, количество, прошлое давление, приток, податливость, давление, нужда, количество после испарения, клеток у щели. FINE – дробность его целых сумм.
const LABEL = 0u; const VOLUME = 1u; const AMOUNT = 2u; const LAST = 3u; const INFLUX = 4u; const GIVE = 5u; const PRESS = 6u; const WANT = 7u; const SUMS = 8u; const GROWN = 18u; const LEAKS = 20u; const FINE = 8192f;
