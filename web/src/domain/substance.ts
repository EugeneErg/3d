/** How a substance resists deformation. The numbers are the ids of laws in the core. */
export const Law = { elastic: 0, plastic: 1, granular: 2, brittle: 3, gas: 4 } as const;
export type Law = (typeof Law)[keyof typeof Law];

/** Physical constants in SI units, and a colour. */
export interface Substance {
  readonly name: string;
  readonly law: Law;
  readonly density: number;
  readonly bulk: number;
  readonly shear: number;
  readonly strength: number;
  readonly friction: number;
  readonly grip: number;
  readonly color: readonly [number, number, number];
}

// Densities are real. Stiffness is lowered: see docs/decisions.md, "Slow sound".
export const stone: Substance = { name: "Камень", law: Law.brittle, density: 2600, bulk: 9e5, shear: 6e5, strength: 1.2e5, friction: 0.8, grip: 0.6, color: [0.60, 0.57, 0.52] };
export const ice: Substance = { name: "Лёд", law: Law.brittle, density: 917, bulk: 3.2e5, shear: 2e5, strength: 2.5e4, friction: 0.35, grip: 0.08, color: [0.62, 0.82, 0.92] };
export const metal: Substance = { name: "Металл", law: Law.plastic, density: 7800, bulk: 3.2e6, shear: 1.6e6, strength: 1.2e5, friction: 0, grip: 0.3, color: [0.55, 0.60, 0.68] };
export const rubber: Substance = { name: "Резина", law: Law.elastic, density: 1100, bulk: 1.6e5, shear: 4e4, strength: 0, friction: 0, grip: 0.8, color: [0.80, 0.22, 0.20] };
export const sand: Substance = { name: "Песок", law: Law.granular, density: 1600, bulk: 3e5, shear: 1.8e5, strength: 0, friction: 0.75, grip: 0.6, color: [0.87, 0.72, 0.44] };

export const soundSpeed = (s: Substance): number => Math.sqrt((s.bulk + (4 * s.shear) / 3) / s.density);
