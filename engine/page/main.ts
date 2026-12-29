import { bench } from "./bench";
import { offer } from "./copy";
import { Detail } from "./detail";
import { Ledger } from "./ledger";
import { measure } from "./measure";
import { Menu } from "./menu";
import { Stage } from "./stage";
import { checkup } from "./checkup";
import { Trouble } from "./trouble";
import { tools } from "./tools";
import { touch } from "./touch";
import { $, number, panel, say } from "./ui";

/** Собирает страницу: видеокарта, сцена, меню, пальцы. Каждая часть живёт в своём файле и о других не знает. */
async function start(): Promise<void> {
  if (!navigator.gpu) throw new Error("Браузер не даёт странице видеокарту (WebGPU). На iPhone нужна iOS 26 или новее.");
  const adapter = await navigator.gpu.requestAdapter({ powerPreference: "high-performance" });
  if (!adapter) throw new Error("WebGPU есть, но видеокарта не нашлась.");
  const gpu = await adapter.requestDevice();
  const trouble = new Trouble(gpu);

  const canvas = $<HTMLCanvasElement>("view"), context = canvas.getContext("webgpu")!;
  const format = navigator.gpu.getPreferredCanvasFormat();
  context.configure({ device: gpu, format, alphaMode: "opaque" });

  const stage = new Stage(gpu, canvas, context, format), detail = new Detail(stage), menu = new Menu(stage), ledger = new Ledger(stage), idle = touch(stage);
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
  tools(stage); menu.open("wave");
  Object.assign(globalThis, { bench: bench(stage, menu, trouble) });

  let flying = 0, shown = 0;
  const loop = () => {
    requestAnimationFrame(loop);
    if (flying > 1 || stage.busy || document.hidden) return;
    const t = performance.now(), e = gpu.createCommandEncoder();
    stage.advance(); stage.draw(e); idle(t);
    gpu.queue.submit([e.finish()]); flying++;
    gpu.queue.onSubmittedWorkDone().then(() => { flying--; });
    detail.tick(t);
    if (t - shown > 400) { shown = t; if (!trouble.show()) say(`${number(stage.way.crowd.many)} ${stage.way.crowd.name} · ${number(1000 / detail.beat)} кадров/с${stage.way.full && stage.tool ? " · больше не поместится" : ""}${ledger.note}`); }
  };
  requestAnimationFrame(loop);
  gpu.queue.onSubmittedWorkDone().then(() => stage.prepare()).catch(() => { /* соберутся, когда понадобятся */ });
}

start().catch(e => { say(""); panel("Не запустилось", [e instanceof Error ? e.message : String(e), navigator.userAgent, "Пришлите снимок этого экрана."]); });
