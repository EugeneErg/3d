import type { Vec3 } from "../math/vector";
import type { Substance } from "../matter/substances";

/** Мир для ядра: место, стенки, вещества и что где лежит с самого начала. Ни о картинке, ни о кнопках здесь ничего. */
export interface World {
  cells: Vec3; size: number;
  /** Что стоит в каждой клетке: свободно, стенка, край мира (см. vessel). */
  solid: Uint32Array<ArrayBuffer>;
  /** Из чего клетки стенок (номер вещества), какой они толщины, м, и температуры в начале, К. */
  made: Uint8Array; thick: number[]; heats: Float32Array;
  /** Сетка вместо открытого верха: пар проходит, жидкость нет. */
  mesh: boolean;
  /** Крышка неплотная: давление под ней равно наружному. */
  gap: boolean;
  /** Ровная тяжесть и тела, которые притягивают. */
  gravity: Vec3; pulls: Pull[];
  /** Все вещества. Порядок любой: ядро не знает, какое из них главное. */
  kinds: Substance[];
  /** Что налито (доли по массе, по местам в kinds) и какой оно температуры, К. Мощность горячего дна, Вт/м². */
  pours: number[]; warmth: number; stove: number;
  /** Окружение: давление в атмосферах (0 – пустота), температура, доли молекул каждого вещества в воздухе. */
  outside: number; outsideWarmth: number; air: number[];
  /** Пылинок в кубометре, на них садится туман. Измерено в паровых струях: 6·10⁹ в отфильтрованном воздухе, 10¹² с дымом (Fourcade и др., 2026, arXiv 2609.14787). Берём кухню. */
  dust: number;
  /** Во сколько раз тепло идёт быстрее, чем в жизни: нагрев и таяние спешат, движение и испарение – нет. Об этом написано на экране. */
  hurry: number;
  /** Счёт: частиц в полной клетке, самая большая скорость, м/с, проходов давления, на сколько частиц хватит места. */
  rest: number; topSpeed: number; sweeps: number; capacity: number;
  /** Номера веществ, которые бывают здесь положенными или брошенными кусками. Застывающее само ядро видит по числам. */
  lumps: number[];
  /** Налитое; что ещё лежит с самого начала и за что держат. */
  start(): Float32Array;
  puts: Drops[]; grip: Grip | null;
}

/** Порция вещества: места и скорости по шесть чисел и своя температура, К. */
export interface Drops { drops: Float32Array; warmth: number; /** Номер вещества, если это не то, что налито. */ made?: number; /** Грани положенного твёрдого, см. ways/gpu/face. */ faces?: Float32Array<ArrayBuffer> }

/** За какую частицу держат кусок, где она, куда её ведут и каков кусок в полразмера. */
export interface Grip { who: number; at: Vec3; to: Vec3; half: Vec3; /** Докуда его можно увести. */ low: Vec3; high: Vec3 }

/** Притягивающий шар: strength – масса, умноженная на постоянную тяготения, м³/с²; radius – его радиус, м. */
export interface Pull { at: Vec3; strength: number; radius: number }

/** Рука: где, с какой скоростью и радиусом, куда вытянута (единичный вектор) и сколько ньютонов на кубометр: тяжёлое сдвинуть труднее. */
export interface Hand { at: Vec3; speed: Vec3; radius: number; way: Vec3; force: number }

/** Плотность налитого, кг/м³: объёмы складываются. */
export const densityOf = (s: Pick<World, "kinds" | "pours">) => 1 / s.kinds.reduce((v, m, k) => v + s.pours[k]! / m.density, 0);
