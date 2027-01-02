/** Волны, которые ветер speed (м/с) разогнал на fetch метрах открытой воды под тяжестью pull: высота, м, и частота самых сильных, Гц (опыт JONSWAP: Hasselmann и др., 1973). */
export function seaOf(speed: number, fetch: number, pull: number): { high: number; beat: number } {
  const far = pull * fetch / speed ** 2; return { high: 0.0016 * Math.sqrt(far) * speed ** 2 / pull, beat: 3.5 * far ** -0.33 * pull / speed };
}
/** Сколько радиан волны частотой beat приходится на метр, если глубина deep: ω² = g·k·th(k·deep). */
export function crowdOf(beat: number, deep: number, pull: number): number {
  const w = (2 * Math.PI * beat) ** 2 / pull; let k = w / Math.sqrt(Math.tanh(w * deep)); for (let n = 0; n < 8; n++) k = 0.5 * (k + w / Math.tanh(k * deep)); return k;
}
/** Во сколько раз волна выше размаха плоской плиты, которая её гонит (Biésel, 1951). */
export function stirs(beat: number, deep: number, pull: number): number { const q = 2 * crowdOf(beat, deep, pull) * deep; return 2 * (Math.cosh(q) - 1) / (Math.sinh(q) + q); }

const LINES = 24, LOW = 0.6, HIGH = 2, PEAK = 3.3, RAMP = 2, GOLD = (Math.sqrt(5) - 1) / 2;
/** Как ходит плита волнопродуктора, м от середины, на такой-то секунде: сумма волн, в которой сильнее всего те, что принёс бы такой ветер. Фазы разложены золотым сечением: волны идут группами и не повторяются. */
export function paddle(speed: number, fetch: number, deep: number, pull: number): (time: number) => number {
  const { high, beat } = seaOf(speed, fetch, pull), step = (HIGH - LOW) / LINES;
  const lines = Array.from({ length: LINES }, (_, n) => {
    const x = LOW + (n + (n * GOLD) % 1) * step, near = Math.exp(-((x - 1) ** 2) / (2 * (x < 1 ? 0.07 : 0.09) ** 2)); return { x, power: x ** -5 * Math.exp(-1.25 * x ** -4) * PEAK ** near, phase: 2 * Math.PI * ((n * n * GOLD) % 1) };
  }), all = lines.reduce((s, l) => s + l.power, 0);
  // Значительная высота – четыре корня из средней высоты в квадрате; у одной волны это половина квадрата её полувысоты.
  const parts = lines.map(({ x, power, phase }) => ({ turn: 2 * Math.PI * x * beat, phase, reach: high / 4 * Math.sqrt(2 * power / all) / stirs(x * beat, deep, pull) }));
  return t => Math.min(1, t / RAMP) * parts.reduce((s, p) => s + p.reach * Math.sin(p.turn * t + p.phase), 0);
}
