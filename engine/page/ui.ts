/** Мелочи страницы: найти, написать, показать лист с таблицей. */
export const $ = <T extends HTMLElement>(id: string) => document.getElementById(id) as T;
export const say = (text: string) => { $("say").textContent = text; };
export const number = (n: number, digits = 0) => n.toLocaleString("ru", { maximumFractionDigits: digits, minimumFractionDigits: digits });

export function panel(title: string, rows: string[], table?: string[][]): void {
  const box = $("panel");
  box.replaceChildren();
  const add = (tag: string, text: string, to: HTMLElement = box) => { const e = document.createElement(tag); e.textContent = text; to.append(e); return e; };
  add("h1", title);
  if (table) {
    const t = add("table", "");
    table.forEach((row, i) => { const r = add("tr", "", t); row.forEach(c => add(i ? "td" : "th", c, r)); });
  }
  rows.forEach(r => add("p", r));
  const close = add("button", "Закрыть") as HTMLButtonElement;
  close.onclick = () => { box.hidden = true; box.dispatchEvent(new Event("close")); };
  box.hidden = false;
}
