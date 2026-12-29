import { numbersIn } from "../math/shared";
import boiling from "./boiling.wgsl";
import gas from "./gas.wgsl";
import matter from "./matter.wgsl";

/** Постоянные природы. Записаны один раз, в законах; здесь их берёт страница: атмосфера, Па; газовая постоянная, Дж/(моль·К); Стефан – Больцман, Вт/(м²·К⁴). */
export const ATMOSPHERE = numbersIn(gas)("ATMOSPHERE"), MOLAR_GAS = numbersIn(matter)("MOLAR_GAS"), STEFAN = numbersIn(boiling)("STEFAN");
