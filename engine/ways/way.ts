/** Способ вести мир. Странице всё равно, частицы внутри или тела. */
export interface Way {
  readonly count: number;
  /** Которое по счёту состояние мира и которое расположение вещества, см. view/model. */
  readonly edition: number; readonly layout: number;
  /** Больше не поместится. */
  readonly full: boolean;
  /** Записывает кусок мира длиной в part шестидесятых секунды, не больше одной. В одной отправке – один кадр. */
  frame(encoder: GPUCommandEncoder, part?: number): void;
  free(): void;
}
