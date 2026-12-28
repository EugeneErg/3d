import { BROKEN } from "../device/build";
import { say } from "./ui";

/** Помнит, что случилось с видеокартой первым: следующие ошибки обычно лишь следствие, и показывать надо не их. */
export class Trouble {
  readonly heard: string[] = [];
  /** Программы, которые не собрались. */
  private readonly broken: string[] = [];
  /** Видеокарта отключилась: дальше ни один кадр не выполнится. */
  lost = "";
  constructor(gpu: GPUDevice) {
    gpu.lost.then(l => { this.lost = `Видеокарта отключилась (${l.reason || "без причины"}): ${l.message || "без пояснения"}`; this.note(this.lost); });
    gpu.onuncapturederror = e => { console.error(e.error.message); this.note(e.error.message); };
    gpu.addEventListener(BROKEN, e => { const { name, message } = (e as CustomEvent<{ name: string; message: string }>).detail; console.error(name, message); this.broken.push(name); this.note(message, `Не собралась программа ${name}: `); });
  }
  /** Safari кладёт в ошибку весь текст программы, за ним замечания, а суть – в строке со словом error. */
  private note(whole: string, title = ""): void { const at = whole.search(/program_source:\d+:\d+: error/), text = title + (at < 0 ? whole.slice(-600) : whole.slice(at)); if (this.heard.length < 8 && !this.heard.includes(text)) this.heard.push(text); this.show(); }
  /** Есть что сказать – говорит и возвращает true. */
  show(): boolean { const first = this.lost || this.heard[0]; if (first) say(`${first.slice(0, 400)}${this.broken.length > 1 ? ` Не собрались ещё: ${this.broken.slice(1).join(", ")}.` : ""}${this.lost ? " Обновите страницу." : ""}`); return !!first; }
}
