import type { AnyScene } from "./scene.ts";
import type { Pool, StiffBody, Stuff, Tool } from "./stiff.ts";
import { granite, ice, wax, wood } from "./stiff.ts";
import type { Vector } from "./vector.ts";

/** A liquid, or what melts into one, as the laws of core/include/flow know it: numbers, no names. */
export interface Substance {
  /** How it looks; water and ice are clear. */
  readonly look: Stuff;
  readonly clear?: boolean;
  /** kg/m3 when just melted and when solid; share of volume for each kelvin of the liquid. */
  readonly liquid: number;
  readonly solid: number;
  readonly swells: number;
  /** Pa s */
  readonly viscosity: number;
  /** Its part in the tension of a border, N/m: between two substances it is the sum of their parts. */
  readonly tension: number;
  /** J/(kg K) */
  readonly heatLiquid: number;
  readonly heatSolid: number;
  /** W/(m K) */
  readonly leads: number;
  /** Share of the heat rays of a black body that it sends out and takes in. */
  readonly gives: number;
  /** Solid below the first temperature, liquid above the second, K; J/kg between them. */
  readonly sets: number;
  readonly melts: number;
  readonly latent: number;
  /** K at the pressure of the room, 0 if it never boils here; J/kg; kg/mol of the vapour. */
  readonly boils: number;
  readonly steams: number;
  readonly molar: number;
  /** Its vapour burns: J/kg (0: it does not), K at which it takes fire by itself, share of it that becomes soot. */
  readonly burns: number;
  readonly fires: number;
  readonly soots: number;
  /** Heat breaks it up (Arrhenius): into a solid, that share of its mass, and a gas; 1/s, K (energy over the gas constant), J/kg. */
  readonly breaks?: { readonly into: Substance; readonly gas: Substance; readonly left: number; readonly often: number; readonly needs: number; readonly takes: number };
  /** Its skin burns in air and leaves `into`: J/kg, kg/(m2 s) and K of what the skin can do, and the share that does not burn. */
  readonly glows?: { readonly into: Substance; readonly heat: number; readonly bites: number; readonly stirs: number; readonly dust: number };
  /** Of the solid: Coulomb's number and the share of speed left after a blow. */
  readonly friction: number;
  readonly bounce: number;
}

/** The part of air in the tension of a surface; what is left of the measured tension belongs to the liquid. */
export const airTension = 0.02;
export const water: Substance = { look: ice, clear: true, liquid: 1000, solid: 917, swells: 3.5e-4, viscosity: 6e-4, tension: 0.072 - airTension, heatLiquid: 4186, heatSolid: 2100, leads: 0.63, gives: 0.96, sets: 273.15, melts: 273.65, latent: 3.34e5, boils: 373.15, steams: 2.26e6, molar: 0.018, burns: 0, fires: 600, soots: 0, friction: ice.friction, bounce: ice.bounce };
/** Wax of a lava lamp: made so heavy that warm it is a little lighter than water and cool a little heavier. It is a mixture and sets over several degrees. */
export const paraffin: Substance = { look: wax, liquid: 996, solid: 1060, swells: 1.1e-3, viscosity: 1e-2, tension: 0.030 - airTension, heatLiquid: 2500, heatSolid: 2200, leads: 0.25, gives: 0.92, sets: 316, melts: 322, latent: 1.9e5, boils: 640, steams: 3e5, molar: 0.35, burns: 4.6e7, fires: 518, soots: 0.06, friction: wax.friction, bounce: wax.bounce };

const never = { sets: 5999, melts: 6000, latent: 1e5, swells: 0, viscosity: 1, tension: 0, boils: 0, steams: 1, molar: 0.03, burns: 0, fires: 600, soots: 0 };
/** Heavy smoke of wood: hot it is a gas that burns, in the cold it turns to fog and tar. One substance stands for hundreds. */
const smoke: Substance = { look: { ...wax, name: "Дёготь", color: [0.16, 0.09, 0.04] }, liquid: 1100, solid: 1150, swells: 7e-4, viscosity: 0.05, tension: 0.015, heatLiquid: 2000, heatSolid: 1800, leads: 0.15, gives: 0.9, sets: 250, melts: 260, latent: 1e5, boils: 430, steams: 4e5, molar: 0.06, burns: 1.17e7, fires: 640, soots: 0.015, friction: 0.4, bounce: 0.1 };
const ash: Substance = { ...never, look: { ...granite, name: "Зола", look: "sand", color: [0.62, 0.60, 0.57] }, liquid: 600, solid: 600, heatLiquid: 900, heatSolid: 900, leads: 0.1, gives: 0.9, friction: 0.6, bounce: 0 };
const coal: Substance = { ...never, look: { ...granite, name: "Уголь", look: "coal", color: [0.035, 0.032, 0.030] }, liquid: 145, solid: 145, heatLiquid: 1300, heatSolid: 1300, leads: 0.2, gives: 0.95, friction: 0.5, bounce: 0.05, glows: { into: ash, heat: 3.28e7, bites: 53, stirs: 9000, dust: 0.02 } };
/** With the 12 % of water that wood in a room has: driving it out takes as much as breaking the wood up, and it goes with the smoke. */
const pine: Substance = { ...never, look: wood, liquid: 520, solid: 520, heatLiquid: 1700, heatSolid: 1700, leads: 0.14, gives: 0.9, friction: wood.friction, bounce: wood.bounce, breaks: { into: coal, gas: smoke, left: 0.196, often: 7e7, needs: 15150, takes: 5.5e5 } };

const made = new Map<Stuff, Substance>([[ice, water], [wood, pine]]);
/** The same matter in the numbers of the new core. What has no numbers for a melt never melts. */
export function substanceOf(s: Stuff): Substance {
  const had = made.get(s);
  if (had) return had;
  const l = s.liquid, melts = l && s.melting ? s.melting : 6000;
  const is: Substance = {
    look: s, clear: l?.clear ?? false, liquid: l?.density ?? s.density, solid: s.density, swells: l?.swells ?? 0, viscosity: l ? l.runs * l.density : 1, tension: l ? l.pulls - airTension : 0,
    heatLiquid: l?.heat ?? s.heatCapacity, heatSolid: s.heatCapacity, leads: s.conductivity, gives: s.gives ?? 0.9, sets: melts - 1, melts, latent: s.meltingHeat ?? 1e5,
    boils: l && l.boils < 1500 ? l.boils : 0, steams: l?.steams ?? 1, molar: l?.molar ?? 0.03, burns: l?.burns?.heat ?? 0, fires: l?.burns?.from ?? 600, soots: l?.burns?.soot ?? 0,  // vapour of metals is left out
    friction: s.friction, bounce: s.bounce,
  };
  made.set(s, is);
  return is;
}

/** A bubble of steam seen from within water: light goes through it, bent the other way. */
export const bubble: Stuff = { ...ice, name: "Пузырь", optics: { index: 1.18, absorption: [0, 0, 0], haze: 0 } };

export interface FlowScene extends AnyScene {
  readonly kind: "flow";
  readonly bodies: readonly StiffBody[];
  readonly pools?: readonly Pool[];
  readonly cell: number;
  readonly fills?: readonly { readonly what: Substance; readonly from: Vector; readonly to: Vector; readonly temperature: number }[];
  /** A warm plate in the floor. */
  readonly plate?: { readonly from: readonly [x: number, z: number]; readonly to: readonly [x: number, z: number]; readonly temperature: number };
  readonly tools?: readonly Tool[];
  readonly ball?: { readonly radius: number; readonly speed: number };
}
