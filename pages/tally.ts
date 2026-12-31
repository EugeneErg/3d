/** Договор сцены с общей страницей: раз в REST сцена говорит, сколько в ней предметов и частиц и сколько кадров она показала.
 * Предмет – то, что едет целиком; частица – то, из чего вещество сложено: капля, блок твёрдого или крупинка. */
export interface Crowd { objects: number; particles: number }
export interface Report extends Crowd { /** Кадров в секунду. */ beat: number }
export const reported = (data: unknown): data is Report => typeof (data as Report | null)?.beat === "number";

const REST = 500;  // мс
/** Каким событием отчёт приходит на общую страницу. */
export const TOLD = "crowd";
/** Рамка своя – говорим с общей страницей прямо; чужая (так её может открыть приложение) – письмом. На iPhone одни письма не доходили. */
function tell(report: Report): void {
  try { parent.dispatchEvent(new CustomEvent(TOLD, { detail: report })); } catch { parent.postMessage(report, "*"); }
}
export class Tally {
  private frames = 0; private since = 0; private asking = false;
  constructor(private readonly crowd: () => Crowd | Promise<Crowd>) {}
  /** Кадр показан в миг t, мс. */
  frame(t: number): void {
    this.since ||= t;
    if (t - this.since < REST) { this.frames++; return; }
    const beat = (this.frames + 1) * 1000 / (t - this.since); this.frames = 0; this.since = t;
    if (this.asking) return;
    this.asking = true;
    Promise.resolve(this.crowd()).then(c => tell({ objects: c.objects, particles: c.particles, beat })).finally(() => { this.asking = false; });
  }
}
