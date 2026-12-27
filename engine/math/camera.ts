import type { Vec3 } from "../world/scene";

export const sub = (a: Vec3, b: Vec3): Vec3 => [a[0] - b[0], a[1] - b[1], a[2] - b[2]];
export const along = (a: Vec3, d: Vec3, k: number): Vec3 => [a[0] + d[0] * k, a[1] + d[1] * k, a[2] + d[2] * k];
export const dot = (a: Vec3, b: Vec3): number => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
export const cross = (a: Vec3, b: Vec3): Vec3 => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
export const unit = (a: Vec3): Vec3 => { const l = Math.hypot(...a) || 1; return [a[0] / l, a[1] / l, a[2] / l]; };

/** Глаз, который ходит вокруг точки. */
export class Camera {
  readonly lens = 0.42; // тангенс половины угла по высоте
  aspect = 1;
  constructor(public look: Vec3, public distance: number, public turn: number, public tilt: number) {}

  /** На узком экране отходим, чтобы сцена помещалась по ширине. */
  private get far(): number { return this.distance * Math.max(1, 0.9 / this.aspect); }
  get forward(): Vec3 {
    const c = Math.cos(this.tilt);
    return [-Math.sin(this.turn) * c, -Math.sin(this.tilt), -Math.cos(this.turn) * c];
  }
  get right(): Vec3 { return unit(cross(this.forward, [0, 1, 0])); }
  get up(): Vec3 { return cross(this.right, this.forward); }
  get eye(): Vec3 { return along(this.look, this.forward, -this.far); }

  /** Луч через точку экрана, x и y от -1 до 1. */
  ray(x: number, y: number): Vec3 {
    return unit(along(along(this.forward, this.right, x * this.lens * this.aspect), this.up, y * this.lens));
  }
}
