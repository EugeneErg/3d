import type { Vector } from "./vector.ts";

/** How light goes through. */
export interface Optics {
  /** Refractive index. */
  readonly index: number;
  /** Share of red, green and blue light absorbed, 1/m. */
  readonly absorption: Vector;
  /** Light scattered by bubbles, 1/m: they make ice white, not the ice itself. */
  readonly haze: number;
}

/** What a substance is grown of. Both its look and its density follow from this one description. */
export interface Structure {
  /** Size of a crystal, m. */
  readonly grain: number;
  /** Shares add up to one. */
  readonly minerals: readonly { readonly name: string; readonly share: number; readonly density: number; readonly color: Vector }[];
}
export const densityOf = (s: Structure): number => s.minerals.reduce((sum, m) => sum + m.share * m.density, 0);

/** Bubbles much larger than a light wave: each blocks twice its cross-section, so scattering is 3/2 share / radius. */
const bubbles = { share: 0.001, radius: 0.0005 };
const scatteredBy = (b: { readonly share: number; readonly radius: number }): number => (1.5 * b.share) / b.radius;
/** Not distilled water but that of a lake: suspended matter takes away red light and throws back some blue-green. */
export const water: Optics & { readonly glow: Vector } = { index: 1.33, absorption: [1.1, 0.32, 0.22], haze: 0, glow: [0.05, 0.20, 0.235] };

/** Matter that keeps its shape until it breaks. All numbers are those of real substances. */
export interface Stuff {
  readonly name: string;
  /** How it is drawn. */
  readonly look: "rock" | "metal" | "sand" | "wood" | "clear" | "rope" | "rubber" | "mirror" | "wax" | "coal";
  readonly color: Vector;
  readonly density: number;
  /** Young's modulus and tensile strength, Pa. Without the latter it does not break. */
  readonly young: number;
  readonly tensile?: number;
  readonly friction: number;
  readonly rolling?: number;
  readonly bounce: number;
  /** Flow of metals, Pa: a part heat does not touch, and a part it helps to overcome, fading with temperature. */
  readonly yield?: { readonly cold: number; readonly thermal: number; readonly cooling: number; readonly hurry: number };
  readonly optics?: Optics;
  readonly structure?: Structure;
  readonly heatCapacity: number;
  /** W/(m K). */
  readonly conductivity: number;
  /** What share of the heat rays of a black body it sends out, and takes in: 0.9 of most matter if not said, less of metals. */
  readonly gives?: number;
  /** Poisson's ratio: how much it thins when stretched. Only for matter that bends visibly. */
  readonly poisson?: number;
  /** Fracture toughness, Pa m^(1/2): what a crack has to overcome to go on. */
  readonly toughness?: number;
  /** Pa: pressed harder than this at one spot, it is crushed there. */
  readonly hardness?: number;
  /** How far thin metal stretches before it tears, a share of its length. */
  readonly stretch?: number;
  /** Matter that burns: J per kg of the gas it gives off, the heat (K) at which it breaks up, the share left as coal. */
  /** kg of water that its pores can take for each kg. */
  readonly soaks?: number;
  readonly burns?: { readonly heat: number; readonly from: number; readonly coal: number };
  readonly melting?: number;
  readonly meltingHeat?: number;
  /** What it is when molten: kg/m3, J/(kg K), boiling K, J/kg, share of volume for each kelvin, kinematic viscosity m2/s, tension at its border N/m. */
  readonly liquid?: { readonly density: number; readonly heat: number; readonly boils: number; readonly steams: number; readonly swells: number; readonly runs: number; /** N/m */ readonly pulls: number;
    /** kg/mol of its vapour. */ readonly molar: number; /** Light goes through it as through water. */ readonly clear?: boolean;
    /** Its vapour burns: J/kg, K at which it takes fire by itself, share of it that becomes soot. */ readonly burns?: { readonly heat: number; readonly from: number; readonly soot: number } };
  /** It thaws into the liquid of the world, so it is made of small cells that can be lost and gained one by one. */
  readonly thaws?: boolean;
}

const graniteStructure: Structure = {
  grain: 0.005,
  minerals: [
    { name: "полевой шпат", share: 0.62, density: 2620, color: [0.68, 0.60, 0.55] },
    { name: "кварц", share: 0.29, density: 2650, color: [0.58, 0.58, 0.59] },
    { name: "слюда", share: 0.09, density: 3000, color: [0.10, 0.10, 0.11] },
  ],
};
export const granite: Stuff = {
  name: "Гранит", look: "rock", color: [0.62, 0.56, 0.52], structure: graniteStructure, density: densityOf(graniteStructure), young: 5e10, tensile: 1e7, toughness: 1.7e6, hardness: 3e9,
  friction: 0.7, bounce: 0.25, heatCapacity: 790, conductivity: 2.8,
};
/** Cement mortar: matte grey, no grains to be seen. */
export const mortar: Stuff = {
  name: "Раствор", look: "rubber", color: [0.66, 0.66, 0.63], density: 2200, young: 2.55e10, tensile: 2.4e6, toughness: 1.34e6, hardness: 1e9, friction: 0.7, bounce: 0.2, heatCapacity: 900, conductivity: 1,
};
export const ice: Stuff = {
  name: "Лёд", look: "clear", color: [0.94, 0.97, 1],
  // 918 kg/m3 of pure ice less the bubbles
  optics: { index: 1.31, absorption: [0.30, 0.06, 0.02], haze: scatteredBy(bubbles) }, density: 918 * (1 - bubbles.share), young: 9e9, tensile: 1.2e6, toughness: 1.1e5, hardness: 1e7,
  friction: 0.12, bounce: 0.2, heatCapacity: 2100, conductivity: 2.2, melting: 273.15, meltingHeat: 3.34e5, thaws: true,
};
/** Window glass. Its strength is that of a sheet with ordinary scratches, far below that of the bonds. */
export const glass: Stuff = {
  name: "Стекло", look: "clear", color: [0.86, 0.94, 0.91], optics: { index: 1.52, absorption: [1.7, 0.45, 0.9], haze: 0 }, density: 2500, young: 7e10, tensile: 2.5e7, toughness: 7.5e5, hardness: 5.5e9,
  friction: 0.4, bounce: 0.3, heatCapacity: 840, conductivity: 1,
};
/** The same glass with silver on one side. */
export const mirror: Stuff = { ...glass, name: "Зеркало", look: "mirror" };
export const steel: Stuff = {
  name: "Сталь", look: "metal", color: [0.50, 0.53, 0.57], density: 7800, young: 2e11,
  friction: 0.4, rolling: 0.012, bounce: 0.35, heatCapacity: 460, conductivity: 50, gives: 0.8,
};
/** Soft iron after Zerilli and Armstrong (1987), without any lowering of strength. */
export const iron: Stuff = {
  name: "Железо", look: "metal", color: [0.50, 0.53, 0.57], density: 7800, young: 2e11, tensile: 6.5e8,
  yield: { cold: 65e6, thermal: 1033e6, cooling: 0.00698, hurry: 0.0595 },
  friction: 0.4, bounce: 0.2, heatCapacity: 460, conductivity: 75, gives: 0.7, melting: 1811, meltingHeat: 2.47e5, liquid: { density: 7000, heat: 820, boils: 3134, steams: 6.1e6, swells: 1.3e-4, runs: 8e-7, pulls: 1.8, molar: 0.0558 },
};
export const lead: Stuff = {
  name: "Свинец", look: "metal", color: [0.36, 0.38, 0.42], density: 11340, young: 1.6e10, tensile: 1.5e7,
  friction: 0.5, rolling: 0.02, bounce: 0.05, heatCapacity: 128, conductivity: 35, gives: 0.6, melting: 600.6, meltingHeat: 2.3e4,
  liquid: { density: 10660, heat: 147, boils: 2022, steams: 8.6e5, swells: 1.2e-4, runs: 2.5e-7, pulls: 0.45, molar: 0.207 },
};
/** Wax of a lava lamp: made as heavy as water, it swells with heat three times as much as water does. */
export const wax: Stuff = {
  name: "Воск", look: "wax", color: [0.86, 0.16, 0.10], density: 1060, young: 2e8, tensile: 2e6,
  friction: 0.4, bounce: 0.1, heatCapacity: 2200, conductivity: 0.25, melting: 320, meltingHeat: 1.9e5,
  liquid: { density: 994, heat: 2500, boils: 640, steams: 3e5, swells: 1.1e-3, runs: 1e-5, pulls: 0.045, molar: 0.35, burns: { heat: 4.6e7, from: 518, soot: 0.06 } },
};
export const oil: Stuff = {
  name: "Масло", look: "wax", color: [0.88, 0.66, 0.12], density: 940, young: 1e8, tensile: 1e6,
  friction: 0.2, bounce: 0.1, heatCapacity: 2000, conductivity: 0.17, melting: 256, meltingHeat: 1.5e5,
  liquid: { density: 930, heat: 2000, boils: 600, steams: 3e5, swells: 7e-4, runs: 6e-5, pulls: 0.025, molar: 0.28, burns: { heat: 3.9e7, from: 640, soot: 0.09 } },
};
/** Ethanol. In life it mixes with water; here liquids of different substances never do. */
export const spirit: Stuff = {
  name: "Спирт", look: "clear", color: [0.93, 0.96, 1], density: 900, young: 1e8, tensile: 1e6, optics: { index: 1.36, absorption: [0.3, 0.1, 0.05], haze: 0 },
  friction: 0.2, bounce: 0.1, heatCapacity: 2000, conductivity: 0.17, melting: 159, meltingHeat: 1.08e5,
  liquid: { density: 789, heat: 2440, boils: 351.4, steams: 8.4e5, swells: 1.1e-3, runs: 1.5e-6, pulls: 0.022, molar: 0.046, clear: true, burns: { heat: 2.68e7, from: 636, soot: 0.008 } },
};
export const wood: Stuff = {
  name: "Сосна", look: "wood", color: [0.76, 0.56, 0.35], density: 520, young: 1e10, hardness: 3e7,
  friction: 0.5, bounce: 0.3, heatCapacity: 1700, conductivity: 0.12, burns: { heat: 1.35e7, from: 600, coal: 0.22 }, soaks: 1.44,
};
/** Soft rubber, about 20 on the Shore A scale. */
export const rubber: Stuff = {
  name: "Резина", look: "rubber", color: [0.62, 0.13, 0.11], density: 1100, young: 6e5, poisson: 0.47,
  friction: 0.8, bounce: 0, heatCapacity: 1900, conductivity: 0.16,
};
/** Grains of quartz; `rolling` stands for their angular shape. */
export const sand: Stuff = {
  name: "Песок", look: "sand", color: [0.86, 0.70, 0.44], density: 2650, young: 7e10,
  friction: 0.6, rolling: 0.2, bounce: 0.05, heatCapacity: 830, conductivity: 0.3,
};

export type StiffShape =
  | { readonly kind: "box"; readonly half: Vector }
  | { readonly kind: "ball"; readonly radius: number }
  /** A bar that bends when overloaded, along its longer horizontal side. */
  | { readonly kind: "rod"; readonly half: Vector }
  /** Thin metal that can be dented and pierced, flat across its smallest side. */
  | { readonly kind: "sheet"; readonly half: Vector }
  /** Matter that bends, cut into pieces of about `spacing`. */
  | { readonly kind: "softBox"; readonly half: Vector; readonly spacing: number }
  | { readonly kind: "softBall"; readonly radius: number; readonly spacing: number }
  | { readonly kind: "grains"; readonly half: Vector; readonly radius: number; /** gaps between grains, 1 when they touch */ readonly apart?: number }
  /** A cone at rest: `centre` is its top above the floor, `slope` rise over run. */
  | { readonly kind: "heap" }

export interface StiffBody {
  /** An electric heater inside, W, that switches off at a temperature, K. Boxes only. */
  readonly heater?: { readonly watts: number; readonly upTo: number };
  readonly stuff: Stuff;
  readonly shape: StiffShape;
  readonly centre: Vector;
  readonly velocity?: Vector;
  readonly temperature?: number;
  /** Bolted to the ground. */
  readonly fixed?: boolean;
}

/** What the hand can do in a scene while its button is on. */
export interface Tool {
  /** A gas burner held at the touched place. */
  readonly torch?: true;
  readonly title: string;
  /** Water falling on the touched place. */
  readonly jet?: { readonly stuff?: Stuff; readonly temperature: number; readonly radius: number; readonly speed: number };
  /** Takes all heat from all water at once, leaving ice this cold, Celsius. A wish, not a process. */
  readonly freeze?: number;
  /** Air blown over everything; `touch` is heat transfer, W/(m2 K). */
  readonly air?: { readonly temperature: number; readonly touch: number };
  /** A stream of air out of nowhere towards the touched place, m/s and m. Magic: it breaks conservation of momentum, and only it. */
  readonly wind?: { readonly speed: number; readonly radius: number };
  /** All water at once gets this temperature, K. A wish, not a process. */
  readonly bath?: number;
  /** What flies at a touch while the button is on. */
  readonly ball?: { readonly stuff: Stuff; readonly radius: number; readonly speed: number; readonly temperature: number };
}

export interface Pool {
  /** What liquid; water if absent. */
  readonly stuff?: Stuff;
  readonly centre: Vector;
  readonly half: Vector;
  readonly temperature: number;
}
