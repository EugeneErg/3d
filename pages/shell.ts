import { SCENES } from "./scenes";
import { reported, TOLD } from "./tally";

// Общая страница: какая сцена, сколько в ней всего и сколько кадров. Что внутри сцены, она не знает.
const find = <T extends HTMLElement>(id: string) => document.getElementById(id) as T;
const pick = find<HTMLSelectElement>("scene"), stage = find<HTMLIFrameElement>("stage"), all = Object.values(SCENES).flat();
const REMEMBERED = "scene", number = (n: number) => Math.round(n).toLocaleString("ru");
const kept = { get: () => { try { return localStorage.getItem(REMEMBERED); } catch { return null; } }, set: (id: string) => { try { localStorage.setItem(REMEMBERED, id); } catch { /* запоминать негде – не беда */ } } };

for (const [title, scenes] of Object.entries(SCENES)) { const group = document.createElement("optgroup"); group.label = title; group.append(...scenes.map(s => new Option(s.title, s.id))); pick.append(group); }
const silent = () => { for (const id of ["objects", "particles", "beat"]) find(id).textContent = "…"; };
/** Прежняя сцена уходит вместе со своей рамкой, а с ней – её память и видеокарта. */
const show = (id: string | null) => {
  const scene = all.find(s => s.id === id) ?? all[0]!;
  pick.value = scene.id; kept.set(scene.id); silent();
  stage.contentWindow!.location.replace(scene.page); stage.title = scene.title;
};
pick.onchange = () => { location.hash = pick.value; };
addEventListener("hashchange", () => show(location.hash.slice(1)));
const hear = (told: unknown) => { if (reported(told)) for (const id of ["objects", "particles", "beat"] as const) find(id).textContent = number(told[id]); };
addEventListener(TOLD, e => hear((e as CustomEvent).detail));
addEventListener("message", e => hear(e.data));
show(location.hash.slice(1) || kept.get());
