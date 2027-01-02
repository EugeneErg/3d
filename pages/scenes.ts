import { CATALOG } from "../engine/page/catalog";

/** Страница ядра. В имени – номер версии: телефон не подсунет прежнюю из памяти. Имя даёт сборка. */
declare const CORE: string;
/** Сцена общей страницы: имя в адресе, как зовётся, где лежит. Все на одном ядре. */
export interface Scene { id: string; title: string; page: string }
const of = (name: string): Scene => ({ id: `water-${name}`, title: CATALOG[name]!.title, page: `${CORE}#${name}` }), SOLID = ["pillars", "bars", "cubes", "lab"], LOOSE = ["strew", "tower", "heap", "glass", "slump"], AIR = ["air", "smoke", "steps", "sooty"];
export const SCENES: Record<string, Scene[]> = {
  "Твёрдое": SOLID.map(of),
  "Жидкость, лёд, тепло": Object.keys(CATALOG).filter(name => !SOLID.includes(name) && !LOOSE.includes(name) && !AIR.includes(name)).map(of),
  "Сыпучее": LOOSE.map(of),
  "Дым, пар, пыль": AIR.map(of),
};
