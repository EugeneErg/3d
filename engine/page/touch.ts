import { along, dot, sub } from "../math/camera";
import type { Vec3 } from "../math/vector";
import type { Stage } from "./stage";

/** Насколько палец может дрогнуть, точек экрана, чтобы касание осталось касанием. */
const SLACK = 8;
/** Один палец толкает жидкость, ведёт брусок или фонарь; два поворачивают и приближают. Возвращает, что делать каждый кадр. */
export function touch(stage: Stage): (now: number) => void {
  const { canvas, camera, painter } = stage;
  const fingers = new Map<number, { x: number; y: number }>();
  let last: { at: Vec3; t: number } | null = null;
  /** Где палец лёг и ещё не сдвинулся: тогда это касание, а не поворот. Там, где толкать нечего, один палец поворачивает, а касание бросает. */
  let tap: { x: number; y: number } | null = null; const dry = () => !stage.way.flows && stage.tool?.kind !== "pour";
  const toward = (e: PointerEvent): Vec3 => { const d = camera.ray(e.clientX / canvas.clientWidth * 2 - 1, 1 - e.clientY / canvas.clientHeight * 2), l = Math.hypot(...d); return d.map(q => q / l) as Vec3; };
  const deep = (e: PointerEvent): Vec3 => {
    const far = stage.way.reaches?.(camera.eye, toward(e)); if (far) return along(camera.eye, toward(e), far);
    const d = camera.ray(e.clientX / canvas.clientWidth * 2 - 1, 1 - e.clientY / canvas.clientHeight * 2);
    return along(camera.eye, d, dot(sub(camera.look, camera.eye), camera.forward) / dot(d, camera.forward));
  };
  /** Что держит палец: насколько он промахнулся мимо середины бруска. */
  let grabbed: Vec3 | null = null;
  /** Точка под пальцем на той же глубине, что и at. */
  const beside = (e: PointerEvent, at: Vec3): Vec3 => { const d = toward(e); return along(camera.eye, d, dot(sub(at, camera.eye), camera.forward) / dot(d, camera.forward)); };
  /** Попал ли палец в брусок, с запасом в сантиметр. */
  const hits = (e: PointerEvent): boolean => {
    const hold = stage.way.flows?.hold; if (!hold || hold.course) return false;
    const d = toward(e), near = [0, 1, 2].map(a => { const one = (hold.at[a]! - hold.half[a]! - 0.01 - camera.eye[a]!) / d[a]!, two = (hold.at[a]! + hold.half[a]! + 0.01 - camera.eye[a]!) / d[a]!; return [Math.min(one, two), Math.max(one, two)]; });
    return Math.max(...near.map(n => n[0]!)) < Math.min(...near.map(n => n[1]!));
  };
  /** Попал ли палец в фонарь: пятно не меньше, чем подушечка пальца на экране. */
  const lights = (e: PointerEvent): boolean => {
    const at = painter.lamp?.at; if (!at) return false;
    const to = sub(at, camera.eye), d = toward(e), t = dot(to, d);
    return t > 0 && Math.hypot(...sub(to, along([0, 0, 0], d, t))) < Math.max(painter.lamp!.light.radius * 1.3, t * camera.lens * 50 / canvas.clientHeight);
  };
  let carried: Vec3 | null = null;
  const release = () => { stage.lead(null); last = null; stage.push(null); grabbed = null; carried = null; };
  canvas.onpointerdown = e => { canvas.setPointerCapture(e.pointerId); fingers.set(e.pointerId, { x: e.clientX, y: e.clientY }); release(); tap = fingers.size === 1 && e.button === 0 ? { x: e.clientX, y: e.clientY } : null; if (!tap || dry()) return; if (stage.tool) stage.use(deep(e)); else if (lights(e)) carried = sub(painter.lamp!.at!, beside(e, painter.lamp!.at!)); else if (hits(e)) grabbed = sub(stage.way.flows!.hold!.at, beside(e, stage.way.flows!.hold!.at)); };
  canvas.onpointerup = e => { if (tap && dry() && stage.tool) stage.use(deep(e)); tap = null; fingers.delete(e.pointerId); release(); };
  canvas.onpointercancel = e => { tap = null; fingers.delete(e.pointerId); release(); };
  canvas.onpointermove = e => {
    const f = fingers.get(e.pointerId);
    if (!f) return;
    const dx = e.clientX - f.x, dy = e.clientY - f.y, turning = fingers.size > 1 || e.buttons === 2 || e.shiftKey || dry(); if (tap && Math.hypot(e.clientX - tap.x, e.clientY - tap.y) > SLACK) tap = null; if (tap && dry()) return;
    if (turning) {
      const other = [...fingers.entries()].find(([id]) => id !== e.pointerId)?.[1];
      if (other) {
        const was = Math.hypot(f.x - other.x, f.y - other.y), now = Math.hypot(e.clientX - other.x, e.clientY - other.y);
        if (was > 20 && now > 20) camera.distance = Math.min(8, Math.max(0.15, camera.distance * was / now));
      }
      camera.turn -= dx * 0.005; camera.tilt = Math.min(1.5, Math.max(-0.02, camera.tilt + dy * 0.004));
      release();
    } else if (stage.tool) stage.lead(deep(e));
    else if (carried && painter.lamp?.at) {
      const { lamp } = painter, to = along(beside(e, lamp.at!), carried, 1); lamp.at = [to[0], Math.max(to[1], lamp.light.radius), to[2]];
    } else if (grabbed) {
      const hold = stage.way.flows?.hold; if (hold) stage.guide(along(beside(e, hold.at), grabbed, 1));
    } else {
      const at = deep(e), t = performance.now();
      // Рука: в баке 20 см в поперечнике, в кастрюле 8. Воду разгоняет не быстрее 25 м/с², ртуть – в 13 раз слабее.
      const wide = Math.min(...stage.scene.cells) * stage.scene.size, fast = Math.min(4, wide * 6);
      if (last && t > last.t) {
        const v = sub(at, last.at).map(d => Math.max(-fast, Math.min(fast, d / Math.max(0.008, (t - last!.t) / 1000)))) as Vec3;
        stage.push({ at, speed: v, radius: Math.max(0.04, 3 * stage.scene.size), way: toward(e), force: 25_000 });
      }
      last = { at, t };
    }
    f.x = e.clientX; f.y = e.clientY;
  };
  canvas.oncontextmenu = e => e.preventDefault();
  canvas.addEventListener("wheel", e => { camera.distance = Math.min(8, Math.max(0.15, camera.distance * Math.exp(e.deltaY * 0.001))); }, { passive: true });
  // Палец лежит неподвижно – рука больше не толкает.
  return now => { if (last && now - last.t > 60) stage.push(null); };
}
