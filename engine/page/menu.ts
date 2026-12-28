import { LIGHTS } from "../matter/lights";
import { SUBSTANCES } from "../matter/substances";
import { cook } from "../world/recipe";
import { RECIPES } from "../world/recipes";
import { calm, forge, maze, pot, wave, type Case, type Scene, type Top } from "../world/scene";
import type { Stage } from "./stage";
import { $, number } from "./ui";

export const SIZES = [30_000, 60_000, 120_000, 250_000, 500_000];
/** Тяжесть для любой сцены: ровная или от тел. Тело стоит в долях размера сцены (x) и собирает свою долю жидкости (share);
 * сила такая, чтобы на поверхности собранного шара тянуло как на Земле, – в баке и в кастрюле одинаково. */
const PULLS: Record<string, { even: number; bodies: { x: number; share: number }[] }> = {
  "Земля": { even: 9.81, bodies: [] }, "Луна": { even: 1.62, bodies: [] }, "Невесомость": { even: 0, bodies: [] },
  "К центру": { even: 0, bodies: [{ x: 0.5, share: 1 }] },
  "Две точки": { even: 0, bodies: [{ x: 0.25, share: 0.5 }, { x: 0.75, share: 0.5 }] },
};
/** Сколько тепла идёт через дно, Вт/м². Домашняя конфорка – примерно средний. */
const FIRES: Record<string, number> = { "Слабый огонь": 10_000, "Средний огонь": 25_000, "Сильный огонь": 80_000 };
const TOPS: Record<string, Top> = { "Холодная крышка": "lid", "Сетка сверху": "mesh", "Верх открыт": "open" };
const CASES: Record<string, Case> = { "Растопить": "melt", "Заморозить": "freeze", "Окунуть холодное": "dip", "Налить на холодное": "pour", "Бросить кусок": "drop" };
/** Положения бегунка: во сколько раз время мира идёт быстрее настоящего. Быстрее – значит больше счёта за кадр, а не крупнее шаг. */
const PACES = [0, 0.1, 0.25, 0.5, 1, 2, 3, 4];
/** Сцены, собранные своими функциями; остальные – рецепты. */
const OWN = { wave: "Волна", calm: "Покой", pot: "Кипение", void: "Вакуум", forge: "Застывание", maze: "Лабиринт" };
/** Где туман и пар: их видно в темноте под лампой, на белом небе – нет. */
const DARK: Name[] = ["pot", "void"];
/** Какой вопрос меню к каким сценам относится. */
const ASKS: Record<string, Name[]> = { many: ["wave", "calm"], what: ["pot", "void", "forge"], case: ["forge"], fire: ["pot"], top: ["pot", "void"], dry: ["void"] };
const TITLES: Record<string, string> = { ...OWN, ...Object.fromEntries(Object.entries(RECIPES).map(([id, r]) => [id, r.name])) }, NAMES = Object.keys(TITLES);
/** Имя сцены: своей или рецепта. */
export type Name = string;
const pick = (id: string) => $<HTMLSelectElement>(id);

/** Меню: что показать и при каких условиях. Знает кнопки и рецепты сцен, а как они считаются – нет. */
export class Menu {
  which: Name = "wave";
  many = 120_000;
  constructor(private readonly stage: Stage) {
    const fill = (id: string, names: string[], then: () => void, chosen?: string) => { const list = pick(id); for (const n of names) list.add(new Option(n, n, n === chosen, n === chosen)); list.onchange = then; };
    const again = () => this.open(this.which, true);
    const sizes = pick("many"); for (const n of SIZES) sizes.add(new Option(`${number(n / 1000)} тыс.`, String(n), n === this.many, n === this.many));
    sizes.onchange = () => { this.many = Number(sizes.value); again(); };
    fill("pull", Object.keys(PULLS), () => this.weigh(stage.solver.scene));
    fill("what", SUBSTANCES.map(s => s.name), again);
    fill("fire", Object.keys(FIRES), again, "Средний огонь");
    fill("case", Object.keys(CASES), () => this.open(this.which));
    fill("top", Object.keys(TOPS), again); pick("dry").onchange = again;
    fill("light", LIGHTS.map(l => l.name), () => stage.shine(this.light));
    // В кастрюле крышка собирает пар. В вакууме пар должен уходить, иначе давление сразу вырастет и кипение кончится.
    const lids: Partial<Record<Name, string>> = { pot: "Верх открыт", void: "Сетка сверху" };
    for (const n of NAMES) { const b = document.createElement("button"); b.id = n; b.textContent = TITLES[n]!; b.onclick = () => { if (lids[n]) pick("top").value = lids[n]; this.open(n); }; $("scenes").append(b); }
    const speed = $<HTMLInputElement>("speed"); speed.max = String(PACES.length - 1); speed.value = String(PACES.indexOf(1));
    speed.oninput = () => { stage.pace = PACES[Number(speed.value)]!; $("pace").textContent = stage.pace ? `×${number(stage.pace, 2).replace(/,?0+$/, "")}` : "пауза"; };
    $("more").onclick = () => this.show($("menu").hidden); $("shut").onclick = () => this.show(false); $("again").onclick = again;
  }

  get light() { return LIGHTS[pick("light").selectedIndex]!; }
  set light(l) { pick("light").selectedIndex = LIGHTS.indexOf(l); this.stage.shine(l); }

  show(open: boolean): void { $("menu").hidden = !open; $("more").setAttribute("aria-expanded", String(open)); }

  open(name: Name, keepLook = false): void {
    if (this.which !== name || !this.stage.solver) pick("light").selectedIndex = DARK.includes(name) ? 1 : 0;
    this.which = name; $("title").textContent = TITLES[name]!;
    for (const n of NAMES) $(n).setAttribute("aria-pressed", String(n === name));
    for (const [id, where] of Object.entries(ASKS)) $(id).parentElement!.hidden = !where.includes(name);
    const scene = this.scene(); this.weigh(scene); this.stage.build(scene, this.light, keepLook);
  }

  private scene(): Scene {
    const top = TOPS[pick("top").value]!, what = SUBSTANCES[pick("what").selectedIndex]!;
    const recipe = RECIPES[this.which]; if (recipe) return cook(recipe);
    switch (this.which) {
      case "wave": return wave(this.many);
      case "calm": return calm(this.many);
      case "maze": return maze(7);
      case "forge": return forge(what, CASES[pick("case").value]!);
      case "pot": return pot(what, 1, what.boils - 1.5, FIRES[pick("fire").value]!, top);
      case "void": return pot({ ...what, volatile: Number(pick("dry").value) }, 0, 293, 0, top);
      default: throw new Error(`Нет такой сцены: ${this.which}`);
    }
  }

  private weigh(scene: Scene): void {
    const { even, bodies } = PULLS[pick("pull").value]!, at = (k: number, part: number) => scene.cells[k]! * scene.size * part;
    scene.gravity = [0, -even, 0];
    // Без ровной тяжести вода улетела бы за край мира: закрываем верх сеткой.
    if (!ASKS.what!.includes(this.which)) scene.mesh = even === 0;
    const volume = scene.capacity / scene.rest * scene.size ** 3, radius = (share: number) => Math.cbrt(3 * volume * share / (4 * Math.PI));
    scene.pulls = bodies.map(b => ({ at: [at(0, b.x), at(1, 0.5), at(2, 0.5)], strength: 9.81 * radius(b.share) ** 2 }));
  }
}
