import type { SceneId } from "../domain/scene.ts";
import { scenes } from "../domain/scene.ts";

/** Buttons, gestures and texts. Knows nothing about physics or drawing. */
export class Controls {
  onScene: (id: SceneId) => void = () => {};
  onTurn: (dx: number, dy: number) => void = () => {};
  onZoom: (factor: number) => void = () => {};
  /** Screen coordinates from -1 to 1, y up. */
  onTap: (x: number, y: number) => void = () => {};

  private readonly buttons = new Map<SceneId, HTMLButtonElement>();
  /** A tool switched on, or null when all are off. */
  onTool: (tool: number | null) => void = () => {};
  private readonly tools: HTMLElement;
  private readonly hint: HTMLElement;
  private readonly status: HTMLElement;
  private frames = 60;
  private quietUntil = 0;

  constructor(page: Document) {
    this.hint = page.querySelector("#hint")!;
    this.tools = page.querySelector("#tools")!;
    this.status = page.querySelector("#status")!;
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

  show(current: SceneId, hint: string): void {
    this.hint.textContent = hint;
    for (const [id, b] of this.buttons) b.setAttribute("aria-pressed", String(id === current));
  }

  offer(titles: readonly string[]): void {
    this.tools.replaceChildren(...titles.map((title, n) => {
      const b = this.tools.ownerDocument.createElement("button");
      b.textContent = title;
      b.setAttribute("aria-pressed", "false");
      b.onclick = () => {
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

  report(framesPerSecond: number, pace: number, pieces: number): void {
    this.frames += (framesPerSecond - this.frames) * 0.05;
    if (performance.now() < this.quietUntil) return;
    this.status.textContent = `Кадров в секунду ${Math.round(this.frames)} · частиц ${pieces} · время идёт на ${Math.min(100, Math.round(pace * 100))} %`;
  }

  private gestures(view: HTMLElement): void {
    const fingers = new Map<number, PointerEvent>();
    let travelled = 0;
    view.onpointerdown = (e) => {
      if (!fingers.size) travelled = 0;
      fingers.set(e.pointerId, e);
      view.setPointerCapture(e.pointerId);
    };
    view.onpointermove = (e) => {
      const before = fingers.get(e.pointerId);
      if (!before) return;
      const dx = e.clientX - before.clientX, dy = e.clientY - before.clientY;
      travelled += Math.hypot(dx, dy);
      const other = [...fingers.values()].find((f) => f.pointerId !== e.pointerId);
      if (other) {
        const gap = (f: PointerEvent) => Math.hypot(f.clientX - other.clientX, f.clientY - other.clientY);
        this.onZoom(gap(before) / Math.max(1, gap(e)));
      } else if (travelled > 6) this.onTurn(dx * 0.008, dy * 0.008);
      fingers.set(e.pointerId, e);
    };
    view.onpointerup = (e) => {
      const r = view.getBoundingClientRect();
      if (fingers.size === 1 && travelled <= 6)
        this.onTap(((e.clientX - r.left) / r.width) * 2 - 1, 1 - ((e.clientY - r.top) / r.height) * 2);
      fingers.delete(e.pointerId);
    };
    view.onpointercancel = (e) => void fingers.delete(e.pointerId);
    view.addEventListener("wheel", (e) => { e.preventDefault(); this.onZoom(e.deltaY > 0 ? 1.08 : 0.93); }, { passive: false });
  }
}
