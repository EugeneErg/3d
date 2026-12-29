import { warmthOf } from "../matter/heat";
import type { Audit } from "../ways/gpu/auditor";
import type { Solver } from "../ways/gpu/solver";
import type { Stage } from "./stage";
import { $, number, panel, say } from "./ui";

const HOMES = ["Жидкость", "Газ", "Стенки", "Плёнка", "Туман", "Снаружи"];
const sum = (a: Audit) => a.given.map((g, k) => a.homes.reduce((s, h) => s + h[k]!, 0) - g);

/** Раз в секунду – сверка книги: средняя температура, сколько осталось и не пропало ли что-нибудь. */
export class Ledger {
  /** Что дописать к строке состояния. */
  note = "";
  private asking = false; private open = false; private whose: Solver | null = null; private first: number[] = [];
  constructor(private readonly stage: Stage) {
    $("panel").addEventListener("close", () => { this.open = false; });
    setInterval(() => { this.ask().catch(() => { this.asking = false; }); }, 1000);
  }
  toggle(): void { this.open = !this.open; if (this.open) this.ask().catch(e => say(String(e))); else $("panel").hidden = true; }

  private async ask(): Promise<void> {
    const { stage } = this; if (this.asking || stage.busy || document.hidden) return; if (!stage.solver) { this.note = ""; return; }
    this.asking = true;
    const from = stage.solver, { scene } = stage, a = await from.audit(), now = sum(a);
    this.asking = false;
    if (from !== stage.solver) return;
    if (this.whose !== from) { this.whose = from; this.first = now; }
    const kg = scene.kinds.reduce((s, _, k) => s + scene.pours[k]! * a.homes[0]![k]!, 0), t = warmthOf(scene.kinds, a.homes[0]!);
    this.note = scene.grip ? " · брусок можно вести пальцем" : from.warm ? ` · ${number(t - 273.15, 1)} °C · ${number(kg, 2)} кг` : "";
    if (this.open) this.show(scene.kinds.map(k => k.name), a, now);
  }

  private show(names: string[], a: Audit, now: number[]): void {
    const grams = (v: number) => number(v * 1000, Math.abs(v) < 0.1 ? 3 : 1), kilo = (v: number) => number(v / 1000, 1), { first } = this;
    panel("Книга учёта", [
      "Сумма по всем местам вместе с ушедшим наружу. «Пропало» должно быть около нуля.",
    ], [["", ...names.map(n => `${n}, г`), "Тепло, кДж"],
      ...HOMES.map((n, i) => [n, ...names.map((_, k) => grams(a.homes[i]![k]!)), kilo(a.homes[i]![8]!)]),
      ["Пропало", ...names.map((_, k) => grams(first[k]! - now[k]!)), kilo(first[8]! - now[8]!)]]);
  }
}
