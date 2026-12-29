import type { View } from "../world/scene";
import type { World } from "../world/world";

/** Что картинка берёт у физики, из чего бы ни был мир. Только читает. */
export interface Model { count: number; /** Которое по счёту состояние мира. */ edition: number; /** Которое расположение вещества: у спящего мира меняются только тепло и газ. */ layout: number }
/** Мир из частиц и клеток. */
export interface Grains extends Model { memory: Record<"place" | "mixes" | "seen" | "flow" | "room" | "store" | "clump" | "shape", GPUBuffer>; freezes: boolean; windy: boolean }
/** Мир из твёрдых тел. */
export interface Things extends Model { body: GPUBuffer; shape: GPUBuffer; /** На сколько тел там мест. */ slots: number }
/** Что ей нужно знать о сцене: сосуд, откуда смотреть и из чего она сделана. */
export type Sight = View & Pick<World, "cells" | "size" | "kinds" | "pours" | "dust" | "lumps">;
