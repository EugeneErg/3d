// Что физика показывает наружу, из чего бы ни был мир. Кто смотрит – картинка, проверки или страница, – она не знает. Только читать.
export interface Model { count: number; /** Которое по счёту состояние мира. */ edition: number; /** Которое расположение вещества: у спящего мира меняются только тепло и газ. */ layout: number }
/** Мир из частиц и клеток. */
export interface Grains extends Model { memory: Record<"place" | "mixes" | "seen" | "flow" | "room" | "store" | "clump" | "shape", GPUBuffer>; freezes: boolean; windy: boolean; /** Держит ли здесь кто-нибудь форму: где он стоит, видно в clump. */ firmly: boolean }
/** Мир из твёрдых тел. */
export interface Things extends Model { body: GPUBuffer; shape: GPUBuffer; /** По номеру грани: какое тело продолжает это за ней, считая с единицы; ноль – там воздух. По номеру тела: где его середина была в целом бруске, м, – чтобы рисунок вещества не рвался на блоках. */ seams: GPUBuffer; rests: GPUBuffer; /** На сколько тел там мест. */ slots: number }
