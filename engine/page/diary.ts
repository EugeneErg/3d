import type { Vec3 } from "../math/vector";
import type { Hand } from "../world/world";

/** Всё, чем страница вмешалась в мир. При повторе то же самое в тот же миг приведёт в то же место. */
export type Deed = ["use", number, Vec3, Vec3] | ["lead", Vec3 | null] | ["push", Hand | null] | ["guide", Vec3] | ["air", number] | ["pull", string];
/** Не длиннее: дальше запись не переслать, и о начале сцены она уже ничего не скажет. */
const MOST = 1500;

/** Дневник сцены: сколько прошло времени мира, в шестидесятых секунды, и что когда сделали. */
export class Diary {
  time = 0; full = true; readonly notes: [number, ...Deed][] = [];
  begin(): void { this.time = 0; this.full = true; this.notes.length = 0; }
  /** Рука меняется каждое движение пальца: на один кадр мира хватит последней записи. */
  note(...deed: Deed): void {
    const at = Math.round(this.time * 100) / 100, last = this.notes[this.notes.length - 1], again = last && last[0] === at && last[1] === deed[0] && (deed[0] === "push" || deed[0] === "lead" || deed[0] === "guide");
    if (again) this.notes.pop(); if (this.notes.length >= MOST) { this.full = false; return; }
    this.notes.push([at, ...deed]);
  }
}
