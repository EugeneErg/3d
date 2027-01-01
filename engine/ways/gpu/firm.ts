/** Тела – глазами воды: занимают место на сетке, отвечают на давление, едут. Из чего они сложены, вода не знает. */
export interface Firm {
  /** До поверхности воды: сколько места заняли тела. */
  enter(pass: GPUComputePassEncoder): void;
  /** До трения и давления: какие грани сетки они заняли и как едут. */
  stamp(pass: GPUComputePassEncoder): void;
  /** Внутри решения: как их толкает нынешнее давление. */
  lean(pass: GPUComputePassEncoder): void;
  /** Едут шаг. flows – есть ли здесь вода, а значит и её толчки. */
  move(pass: GPUComputePassEncoder, flows: boolean): void;
  /** Вода уже на новом месте: выпустить ту, что оказалась внутри. */
  clear(pass: GPUComputePassEncoder): void;
}
