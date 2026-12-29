import { LIGHTS } from "../matter/lights";
import type { Scene } from "../world/scene";
import { weigh, WEIGHTS, type Weight } from "../world/weight";
import { ASKS, CATALOG, type Answers, type Ask, type AskName } from "./catalog";
import type { Stage } from "./stage";
import { $, number } from "./ui";

/** Положения бегунка: во сколько раз время мира идёт быстрее настоящего. Быстрее – значит больше счёта за кадр, а не крупнее шаг. */
const PACES = [0, 0.1, 0.25, 0.5, 1, 2, 3, 4];
const asks = Object.entries(ASKS) as [AskName, Ask][];

/** Что выбрано в меню. */
export interface Choice { which: string; asks: Partial<Record<AskName, string>>; light: string; pull: string; pace: number }

/** Меню: какую сцену показать и при каких условиях. Какие бывают сцены и вопросы – говорит каталог. */
export class Menu {
  which = "";
  private readonly lists = {} as Record<AskName, HTMLSelectElement>;
  private readonly light_: HTMLSelectElement; private readonly pull: HTMLSelectElement;
  constructor(private readonly stage: Stage) {
    const again = () => this.open(this.which, true);
    const list = (title: string, names: string[], chosen: string | undefined, then: () => void) => {
      const label = document.createElement("label"), box = document.createElement("select"); label.textContent = title; label.append(box); $("asks").append(label);
      for (const n of names) box.add(new Option(n, n, n === chosen, n === chosen)); box.onchange = then; return box;
    };
    this.light_ = list("Свет", LIGHTS.map(l => l.name), undefined, () => stage.shine(this.light)); this.pull = list("Тяжесть", WEIGHTS, undefined, () => this.pulls(this.pull.value));
    for (const [id, a] of asks) { this.lists[id] = list(a.title, Object.keys(a.answers), a.usual, again); this.lists[id].id = id; }
    this.pull.id = "pull"; this.light_.id = "light";
    for (const [id, { title, usual }] of Object.entries(CATALOG)) { const b = document.createElement("button"); b.id = id; b.textContent = title; b.onclick = () => { for (const [q, v] of Object.entries(usual ?? {})) this.lists[q as AskName].value = v; this.open(id); }; $("scenes").append(b); }
    const speed = $<HTMLInputElement>("speed"); speed.max = String(PACES.length - 1); speed.value = String(PACES.indexOf(1));
    speed.oninput = () => { stage.pace = PACES[Number(speed.value)]!; $("pace").textContent = stage.pace ? `×${number(stage.pace, 2).replace(/,?0+$/, "")}` : "пауза"; };
    $("more").onclick = () => this.show($("menu").hidden); $("shut").onclick = () => this.show(false); $("again").onclick = again;
  }

  get light() { return LIGHTS[this.light_.selectedIndex]!; }
  set light(l) { this.light_.selectedIndex = LIGHTS.indexOf(l); this.stage.shine(l); }

  get choice(): Choice { return { which: this.which, asks: Object.fromEntries(asks.map(([id]) => [id, this.lists[id].value])), light: this.light_.value, pull: this.pull.value, pace: this.stage.pace }; }
  set choice({ which, asks: chosen, light, pull }) { for (const [id, v] of Object.entries(chosen)) this.lists[id as AskName].value = v!; this.pull.value = pull; this.open(which); this.light_.value = light; this.stage.shine(this.light); }
  /** Сменить тяжесть на ходу. */
  pulls(name: string): void { this.pull.value = name; this.stage.diary.note("pull", name); this.settle(this.stage.scene); }

  show(open: boolean): void { $("menu").hidden = !open; $("more").setAttribute("aria-expanded", String(open)); }

  open(name: string, keepLook = false): void {
    const entry = CATALOG[name]; if (!entry) throw new Error(`Нет такой сцены: ${name}`);
    if (this.which !== name) this.light_.selectedIndex = entry.dark ? 1 : 0;
    this.which = name; $("title").textContent = entry.title;
    for (const n of Object.keys(CATALOG)) $(n).setAttribute("aria-pressed", String(n === name));
    for (const [id] of asks) this.lists[id].parentElement!.hidden = !entry.asks?.includes(id);
    const answers = Object.fromEntries(asks.map(([id, a]) => [id, a.answers[this.lists[id].value]])) as Answers, scene = entry.make(answers);
    this.settle(scene); this.stage.build(scene, this.light, keepLook);
  }

  private settle(scene: Scene): void { weigh(scene, this.pull.value as Weight, Boolean(CATALOG[this.which]!.asks?.includes("top"))); }
}
