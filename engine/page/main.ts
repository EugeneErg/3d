import { bench } from "./bench";
import { offer } from "./copy";
import { Detail } from "./detail";
import { Ledger } from "./ledger";
import { measure } from "./measure";
import { Tally } from "../../pages/tally";
import { CATALOG } from "./catalog";
import { Menu } from "./menu";
import { Stage } from "./stage";
import { checkup } from "./checkup";
import { Trouble } from "./trouble";
import { tools } from "./tools";
import { Ways } from "../ways/ways";
import { lab } from "./lab/panel";
import { notes } from "./notes";
import { touch } from "./touch";
import { $, panel, say } from "./ui";

/** Собирает страницу: видеокарта, сцена, меню, пальцы. Каждая часть живёт в своём файле и о других не знает. */
async function start(): Promise<void> {
  if (!navigator.gpu) throw new Error("Браузер не даёт странице видеокарту (WebGPU). На iPhone нужна iOS 26 или новее.");
  const adapter = await navigator.gpu.requestAdapter({ powerPreference: "high-performance" });
  if (!adapter) throw new Error("WebGPU есть, но видеокарта не нашлась.");
  const gpu = await adapter.requestDevice(); await Ways.ready();
  const trouble = new Trouble(gpu);

  const canvas = $<HTMLCanvasElement>("view"), context = canvas.getContext("webgpu")!;
  const format = navigator.gpu.getPreferredCanvasFormat();
  context.configure({ device: gpu, format, alphaMode: "opaque" });

  const stage = new Stage(gpu, canvas, context, format), detail = new Detail(stage), menu = new Menu(stage), ledger = new Ledger(stage), idle = touch(stage), write = notes(stage), sheet = lab(stage);
  $("book").onclick = () => { menu.show(false); ledger.toggle(); };
  /** Пока идёт замер или проверка, остальные кнопки не работают. */
  const alone = (work: () => Promise<void>) => async () => {
    const all = [...document.querySelectorAll<HTMLButtonElement | HTMLSelectElement>("#bar :is(button,input),#tools button,#menu :is(button,select)")];
    all.forEach(b => { b.disabled = true; }); menu.show(false);
    try { await work(); } catch (e) { say(String(e)); }
    all.forEach(b => { b.disabled = false; });
  };
  $("measure").onclick = alone(() => measure(stage, menu, detail)); $("check").onclick = alone(() => checkup(stage, menu, trouble));
  $("copy").onclick = () => { menu.show(false); offer(stage, menu, trouble, detail.beat).catch(e => say(String(e))); };
  // Какую сцену показать, говорит адрес: его меняет общая страница.
  const asked = () => { const name = location.hash.slice(1); return name in CATALOG ? name : "wave"; };
  tools(stage); menu.enter(asked()); addEventListener("hashchange", () => menu.enter(asked()));
  Object.assign(globalThis, { bench: bench(stage, menu, trouble) });

  const tally = new Tally(() => stage.way.crowd());
  let flying = 0, shown = 0;
  const loop = () => {
    requestAnimationFrame(loop);
    if (flying > 1 || stage.busy || document.hidden) return;
    const t = performance.now(), e = gpu.createCommandEncoder();
    stage.advance(); stage.draw(e); idle(t); write(); sheet();
    gpu.queue.submit([e.finish()]); flying++;
    gpu.queue.onSubmittedWorkDone().then(() => { flying--; });
    detail.tick(t);
    tally.frame(t);
    if (t - shown > 400) { shown = t; if (!trouble.show()) say([stage.way.full && stage.tool ? "Больше не поместится" : "", ledger.note].filter(Boolean).join(" · ")); }
  };
  requestAnimationFrame(loop);
  gpu.queue.onSubmittedWorkDone().then(() => stage.prepare()).catch(() => { /* соберутся, когда понадобятся */ });
}

start().catch(e => { say(""); panel("Не запустилось", [e instanceof Error ? e.message : String(e), navigator.userAgent, "Пришлите снимок этого экрана."]); });
