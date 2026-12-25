/**
 * What a substance is: numbers in SI units and a colour. Nothing here says "brittle", "metal" or "loose":
 * that follows from which limit is reached first at the current temperature and speed.
 */
export interface Substance {
  readonly name: string;
  readonly color: readonly [number, number, number];
  readonly density: number;
  /** Resistance to compression and to change of shape, Pa. */
  readonly bulk: number;
  readonly shear: number;
  /** Stress of plastic flow, Pa. Absent: it never flows. */
  readonly yield?: number;
  /** The part of it that heat overcomes: value at absolute zero, Pa. */
  readonly thermalYield?: number;
  /** How that part fades with temperature, 1/K, and how much a fast blow makes up for heat. */
  readonly yieldCooling?: number;
  readonly yieldHurry?: number;
  /** Tension that tears it, Pa. Absent: it cannot be torn. */
  readonly tensile?: number;
  /** Friction between broken pieces, and against walls. */
  readonly friction?: number;
  readonly grip?: number;
  /** How fast vibrations die out inside, 1/s. */
  readonly loss?: number;
  /** Pa*s, when melted. */
  readonly viscosity?: number;
  /** J/(kg K), W/(m K), K, J/kg. */
  readonly heatCapacity: number;
  readonly conductivity: number;
  readonly melting?: number;
  readonly meltingHeat?: number;
  /** Matter created hotter than this is a gas with pressure = density * gasConstant * temperature. */
  readonly boiling?: number;
  readonly gasConstant?: number;
}

// Densities and heat are real. Stiffness and strength are lowered: see docs/decisions.md, "Slow sound".
/** Hardened steel of test machines: taken as never yielding, so that only the tested piece changes. */
export const hardened: Substance = {
  name: "Закалённая сталь", color: [0.36, 0.38, 0.42], density: 7800, bulk: 3.2e6, shear: 1.6e6,
  grip: 0.3, loss: 14, heatCapacity: 460, conductivity: 50,
};
export const rubber: Substance = {
  name: "Резина", color: [0.80, 0.22, 0.20], density: 1100, bulk: 1.6e5, shear: 4e4, tensile: 4e5,
  friction: 0.8, grip: 0.8, loss: 12, heatCapacity: 1900, conductivity: 0.15,
};
