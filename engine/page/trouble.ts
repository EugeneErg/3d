import { say } from "./ui";

/** Помнит, что случилось с видеокартой первым: следующие ошибки обычно лишь следствие, и показывать надо не их. */
export class Trouble {
  readonly heard: string[] = [];
  /** Видеокарта отключилась: дальше ни один кадр не выполнится. */
  lost = "";
  constructor(gpu: GPUDevice) {
    gpu.lost.then(l => { this.lost = `Видеокарта отключилась (${l.reason || "без причины"}): ${l.message || "без пояснения"}`; this.note(this.lost); });
    gpu.onuncapturederror = e => { console.error(e.error.message); this.note(e.error.message); };
  }
  private note(text: string): void { if (this.heard.length < 8 && !this.heard.includes(text)) this.heard.push(text); this.show(); }
  /** Есть что сказать – говорит и возвращает true. */
  show(): boolean { const first = this.lost || this.heard[0]; if (first) say(`${first.slice(0, 240)}${this.lost ? ". Обновите страницу." : ""}`); return !!first; }
}
