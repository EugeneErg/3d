import { CATALOG } from "../engine/page/catalog";

/** Сцена общей страницы: имя в адресе, как зовётся, где лежит. Все на одном ядре. */
export interface Scene { id: string; title: string; page: string }
const of = (name: string): Scene => ({ id: `water-${name}`, title: CATALOG[name]!.title, page: `water.html#${name}` }), SOLID = ["pillars", "bars", "cubes", "lab"];
export const SCENES: Record<string, Scene[]> = {
  "Твёрдое": SOLID.map(of),
  "Жидкость, лёд, тепло": Object.keys(CATALOG).filter(name => !SOLID.includes(name)).map(of),
};
