import { Lab } from "../../ways/cpu/lab";
import type { Sample } from "../../ways/cpu/sample";
import { names, type Point, type Range, tests } from "../../world/lab";
import type { Stage } from "../stage";
import { $, number } from "../ui";
import { plot } from "./chart";

const range = ([a, b]: Range, digits: number): string => a === b ? number(a, digits) : `${number(a, digits)}–${number(b, digits)}`, fine = (size: number): number => size < 1 ? 2 : size < 100 ? 1 : 0;
/** Высота кривой в точке e. */
const along = (line: readonly Point[], e: number): number | undefined => { const k = line.findIndex(p => p[0] >= e); if (k < 0) return undefined; if (!k) return line[0]![1]; const [a, b] = [line[k - 1]!, line[k]!]; return a[1] + (b[1] - a[1]) * (e - a[0]) / (b[0] - a[0] || 1); };
type Row = readonly [name: string, real: string, ours: string];
const wait = (s: Sample): string => s.settled ? "" : "…";
/** Главное число образца: измеренное и наше. */
function chief(s: Sample, name: string): Row {
  const { known, at } = s.trial, real = at && known.curve ? along(known.curve, at) : undefined, ours = at ? along(s.line, at) : s.peak;
  return [name, real !== undefined ? number(real, fine(real)) : known.peak ? range(known.peak, known.peak[0] % 1 ? 1 : 0) : "–", ours === undefined ? "…" : number(ours, fine(ours)) + (at ? "" : wait(s))];
}
function rows(s: Sample): Row[] {
  const { trial, test } = s, { known } = trial, all = [chief(s, trial.at ? `Напряжение при ${trial.at} %, МПа` : test.peak)];
  if (test.until && known.until) all.push([test.until, range(known.until, trial.digits), number(s.until, trial.digits) + wait(s)]);
  if (test.extra && (trial.extra || !test.loads)) all.push([test.extra[0], trial.extra ? range(trial.extra, 0) : "–", number(s.extra * test.extra[1], 0) + wait(s)]);
  return all;
}
const told = (s: Sample): string => s.broken ? "Разрушился." : s.over ? s.torn ? "Надорван, но не разошёлся." : "Готово, цел." : s.torn ? "Трескается." : "Держит.";

/** Лист испытаний: наша кривая рядом с измеренной, таблица и пояснение. Виден, только когда идёт опыт. Возвращает, что делать каждый кадр. */
export function lab(stage: Stage): () => void {
  const chart = $<HTMLCanvasElement>("chart"), table = $("rows"); let tall = 0;
  // Что и чем испытываем, выбирают здесь же, а не в меню. Спрашивает по-прежнему меню.
  for (const id of ["trial", "sample"]) { const list = $(id), label = list.parentElement!; $("picks").append(list); list.setAttribute("aria-label", label.textContent!); label.remove(); }
  stage.changed.push(() => {
    const { way } = stage, on = way instanceof Lab; document.body.classList.toggle("lab", on); $("lab").hidden = !on; dispatchEvent(new Event("resize")); tall = 0; if (!on) return;
    const { plan } = way, test = tests[plan.way]!, one = plan.kinds.length === 1 ? test.trials[plan.kinds[0]!]! : null;
    const haste = one?.fast && one.fast > 1 ? ` Показ ускорен в ${one.fast} раз.` : one?.fast && !test.loads ? ` Показ замедлен в ${Math.round(1 / one.fast)} раз.` : "";
    $("note").textContent = one ? one.note + haste : test.note ?? "Числа у каждого вещества свои; подробности и кривая – если выбрать одно."; $("real").textContent = one?.real ?? test.real ?? "в жизни"; chart.hidden = !one;
  });
  /** Отходим настолько, чтобы образцы поместились: они тянутся. */
  const fit = (way: Lab): void => {
    const { camera } = stage, high = way.tall, test = tests[way.plan.way]!, n = way.plan.kinds.length, span = Math.max(n > 1 ? n * test.apart : 0, test.wide ?? 0);
    if (!high || Math.abs(high - tall) < 0.002 || (tall && way.samples.some(s => s.parted))) return;
    const far = (h: number): number => Math.max(h * 1.9 + 0.1, span * 1.25 / Math.max(camera.aspect, 0.9) + 0.05); camera.distance = tall ? camera.distance * far(high) / far(tall) : far(high); tall = high; camera.look = [camera.look[0], stage.scene.reach.low[1] + high / 2, camera.look[2]];
  };
  return () => {
    const { way } = stage; if (!(way instanceof Lab) || !way.samples.length) return; fit(way);
    const { samples, plan: { kinds } } = way, one = samples.length === 1 ? samples[0]! : null; if (one) plot(chart, one.trial.known, one.test.axes, one.line);
    const all = one ? rows(one) : samples.map((s, k) => chief(s, `${names[kinds[k]!]}: ${s.trial.at ? `МПа при ${s.trial.at} %` : s.test.axes.up}`)), done = samples.filter(s => s.settled).length;
    table.replaceChildren(...all.map(row => { const tr = document.createElement("tr"); row.forEach(text => { const td = document.createElement("td"); td.textContent = text; tr.append(td); }); return tr; }));
    $("state").textContent = `${one ? told(one) : done < samples.length ? `Готово ${done} из ${samples.length}.` : "Все готовы."} Счёт на кадр ${number(way.usual, 1)} мс, худший ${number(way.worst)} мс`;
  };
}
