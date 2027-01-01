import { CATALOG } from "../engine/page/catalog";

/** Сцена общей страницы: имя в адресе, как зовётся, где лежит. Все на одном ядре, кроме «Испытаний»: у них пока своя страница. */
export interface Scene { id: string; title: string; page: string }
const of = (name: string): Scene => ({ id: `water-${name}`, title: CATALOG[name]!.title, page: `water.html#${name}` }), SOLID = ["pillars", "bars", "cubes"];
export const SCENES: Record<string, Scene[]> = {
  "Твёрдое": [...SOLID.map(of), { id: "trial", title: "Испытания: у нас и в жизни", page: "trial.html" }],
  "Жидкость, лёд, тепло": Object.keys(CATALOG).filter(name => !SOLID.includes(name)).map(of),
};
