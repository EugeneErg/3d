import { CATALOG } from "../engine/page/catalog";

/** Сцена общей страницы: имя в адресе, как зовётся, где лежит. Новая сцена – новая строка. */
export interface Scene { id: string; title: string; page: string }
export const SCENES: Record<string, Scene[]> = {
  "Твёрдое": [
    { id: "pillars", title: "Шар и столбы", page: "pillars.html" },
    { id: "trial", title: "Испытания: у нас и в жизни", page: "trial.html" },
    { id: "bars", title: "Два бруска", page: "crash.html" },
    { id: "cubes", title: "Четыре куба", page: "law.html" },
  ],
  // «Удар» движка – тот же шар по столбам, но на прежнем законе: он остаётся для проверок, пока новый не переехал на видеокарту.
  "Жидкость, лёд, тепло": Object.entries(CATALOG).filter(([name]) => name !== "blow").map(([name, { title }]) => ({ id: `water-${name}`, title, page: `water.html#${name}` })),
};
