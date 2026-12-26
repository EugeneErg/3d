import type { SceneId } from "../domain/scene.ts";
import { scenes } from "../domain/scene.ts";

/** Buttons, gestures and texts. Knows nothing about physics or drawing. */
export class Controls {
  onScene: (id: SceneId) => void = () => {};
  onTurn: (dx: number, dy: number) => void = () => {};
  onZoom: (factor: number) => void = () => {};
  /** Screen coordinates from -1 to 1, y up. */
  onTap: (x: number, y: number) => void = () => {};

  /** A finger went down: returns true when it took hold of something. */
  onGrab: (x: number, y: number) => boolean = () => false;
  onDrag: (x: number, y: number) => void = () => {};

  private readonly buttons = new Map<SceneId, HTMLButtonElement>();
  /** A tool switched on, or null when all are off. */
  onTool: (tool: number | null) => void = () => {};
  /** A small lamp instead of the sun. */
  onLight: (lamp: boolean) => void = () => {};
  private readonly tools: HTMLElement;
  private readonly hint: HTMLElement;
  private readonly status: HTMLElement;
  private span = 17;
  private counted = 0;
  private drawn = 0;
  private quietUntil = 0;

  constructor(page: Document) {
    this.hint = page.querySelector("#hint")!;
    this.tools = page.querySelector("#tools")!;
    this.status = page.querySelector("#status")!;
    const light = page.querySelector<HTMLButtonElement>("#light")!;
    light.onclick = () => {
      const lamp = light.getAttribute("aria-pressed") !== "true";
      light.setAttribute("aria-pressed", String(lamp));
      light.textContent = lamp ? "Свет: лампа" : "Свет: солнце";
      this.onLight(lamp);
    };
    const bar = page.querySelector("#scenes")!;
    for (const id of Object.keys(scenes) as SceneId[]) {
      const b = page.createElement("button");
      b.textContent = scenes[id].title;
      b.onclick = () => this.onScene(id);
      bar.append(b);
      this.buttons.set(id, b);
    }
    this.gestures(page.querySelector("#view")!);
  }

  darken(dark: boolean): void {
    document.body.classList.toggle("dark", dark);
  }

  show(current: SceneId, hint: string, dark: boolean): void {
    this.darken(dark);
    this.hint.textContent = hint;
    for (const [id, b] of this.buttons) b.setAttribute("aria-pressed", String(id === current));
  }

  /** `once`: acts at every press and does not stay on. */
  offer(tools: readonly { readonly title: string; readonly once: boolean }[]): void {
    this.tools.replaceChildren(...tools.map(({ title, once }, n) => {
      const b = this.tools.ownerDocument.createElement("button");
      b.textContent = title;
      b.setAttribute("aria-pressed", "false");
      b.onclick = () => {
        if (once) { this.onTool(n); return; }
        const on = b.getAttribute("aria-pressed") !== "true";
        for (const other of this.tools.children) other.setAttribute("aria-pressed", "false");
        b.setAttribute("aria-pressed", String(on));
        this.onTool(on ? n : null);
      };
      return b;
    }));
  }

  say(text: string): void {
    this.status.textContent = text;
    this.quietUntil = performance.now() + 4000;
  }

  /** All times in ms: the whole frame, the physics in it, and the script that prepares the picture; the rest is the video card. */
  report(span: number, counted: number, drawn: number, pace: number, pieces: number, note: string | null): void {
    this.span += (span - this.span) * 0.05;
    this.counted += (counted - this.counted) * 0.05;
    this.drawn += (drawn - this.drawn) * 0.05;
    if (performance.now() < this.quietUntil) return;
    this.status.textContent = `${note ? `${note}\n` : ""}Кадров в секунду ${Math.round(1000 / Math.max(this.span, 1))} · частиц ${pieces} · время идёт на ${Math.min(100, Math.round(pace * 100))} %\nФизика ${this.counted.toFixed(0)} мс · подготовка картинки ${this.drawn.toFixed(0)} мс${this.span > 20 ? ` · видеокарта и ожидание ${Math.max(0, this.span - this.counted - this.drawn).toFixed(0)} мс` : ""}`;
  }

  private gestures(view: HTMLElement): void {
    const fingers = new Map<number, PointerEvent>();
    let travelled = 0, holding = false;
    const place = (e: PointerEvent): [number, number] => {
      const r = view.getBoundingClientRect();
      return [((e.clientX - r.left) / r.width) * 2 - 1, 1 - ((e.clientY - r.top) / r.height) * 2];
    };
    view.onpointerdown = (e) => {
      if (!fingers.size) { travelled = 0; holding = this.onGrab(...place(e)); }
      fingers.set(e.pointerId, e);
      view.setPointerCapture(e.pointerId);
    };
    view.onpointermove = (e) => {
      const before = fingers.get(e.pointerId);
      if (!before) return;
      const dx = e.clientX - before.clientX, dy = e.clientY - before.clientY;
      travelled += Math.hypot(dx, dy);
      if (holding) { this.onDrag(...place(e)); fingers.set(e.pointerId, e); return; }
      const other = [...fingers.values()].find((f) => f.pointerId !== e.pointerId);
      if (other) {
        const gap = (f: PointerEvent) => Math.hypot(f.clientX - other.clientX, f.clientY - other.clientY);
        this.onZoom(gap(before) / Math.max(1, gap(e)));
      } else if (travelled > 6) this.onTurn(dx * 0.008, dy * 0.008);
      fingers.set(e.pointerId, e);
    };
    view.onpointerup = (e) => {
      if (fingers.size === 1 && travelled <= 6 && !holding) this.onTap(...place(e));
      if (fingers.size === 1) holding = false;
      fingers.delete(e.pointerId);
    };
    view.onpointercancel = (e) => void fingers.delete(e.pointerId);
    view.addEventListener("wheel", (e) => { e.preventDefault(); this.onZoom(e.deltaY > 0 ? 1.08 : 0.93); }, { passive: false });
  }
}
