import { dot, sub } from "../math/camera";
import type { Stage } from "./stage";
import { $ } from "./ui";

/** Подписи у тел: кто это и что с ним стало. Каждый кадр ставит их на место; какие они – говорит мир. */
export function notes(stage: Stage): () => void {
  const box = $("notes");
  return () => {
    const { camera, canvas, way } = stage, all = way.notes ?? [];
    while (box.children.length > all.length) box.lastChild!.remove(); while (box.children.length < all.length) box.append(document.createElement("p"));
    all.forEach(({ at, title, text }, k) => {
      const p = box.children[k] as HTMLElement, to = sub([at[0], at[1] + 0.06, at[2]], camera.eye), deep = dot(to, camera.forward), x = dot(to, camera.right) / (deep * camera.lens * camera.aspect), y = dot(to, camera.up) / (deep * camera.lens);
      p.hidden = deep <= 0; p.style.transform = `translate(-50%,-100%) translate(${((x + 1) / 2 * canvas.clientWidth).toFixed(1)}px,${((1 - y) / 2 * canvas.clientHeight).toFixed(1)}px)`;
      const line = `${title}\n${text}`; if (p.innerText !== line) { const b = document.createElement("b"); b.textContent = title; p.replaceChildren(b, document.createElement("br"), text); }
    });
  };
}
