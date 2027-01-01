import { ROOM } from "../world/usual";
import type { Stage } from "./stage";
import { $ } from "./ui";

/** Ряд кнопок: что делает палец в этой сцене и какой воздух в комнате. Какие они – говорит рецепт. */
export function tools(stage: Stage): void {
  const row = $("tools"), make = (title: string, press: (b: HTMLButtonElement) => void) => { const b = document.createElement("button"); b.textContent = title; b.onclick = () => press(b); row.append(b); return b; };
  stage.changed.push(() => {
    const { tools: list, hint, hurry } = stage.scene, hands: HTMLButtonElement[] = [], airs: HTMLButtonElement[] = [];
    const only = (all: HTMLButtonElement[], b?: HTMLButtonElement) => { for (const o of all) o.setAttribute("aria-pressed", String(o === b)); };
    row.replaceChildren(); row.hidden = !list.length; stage.tool = null;
    $("hint").textContent = [hint, hurry > 1 ? `Тепло идёт в ${hurry} раз быстрее, чем в жизни, остальное – как в жизни.` : ""].filter(Boolean).join(" ");
    if (!list.length) return;
    // Рука нужна жидкости. Где течь нечему, сразу в руке первый инструмент.
    if (stage.way.flows) hands.push(make("Рука", b => { stage.tool = null; only(hands, b); })); else stage.tool = list.find(t => t.kind !== "air") ?? null;
    for (const t of list) {
      if (t.kind !== "air") hands.push(make(t.title, b => { stage.tool = t; only(hands, b); }));
      else airs.push(make(t.title, b => { const on = b.getAttribute("aria-pressed") !== "true"; stage.air(on ? t.warmth : ROOM); only(airs, on ? b : undefined); }));
    }
    only(hands, hands[0]); only(airs);
  });
}
