// Связь – всё, что соединяет неизвестные: часть вещества, касание, трещина. Решатель спрашивает у любой одно и то же.
#pragma once
#include <vector>
#include <array>
#include "unknown.h"
// Сила связи берётся одним из двух способов. Упругое – среднее между началом и концом шага: энергия цела, волна доходит. Касание – в конце шага: столкновение короче шага, и отскок ему задаёт закон, а не схема.
struct Link {
  bool last = false, over = false;                                                             // over – отслужила, мир её уберёт
  virtual ~Link() = default;
  virtual void loosen() {}                                                                    // предел трения – по нынешней опоре; внутри круга он постоянен, и у задачи одна низшая точка
  virtual void look(const std::vector<Unknown>& u) = 0;                                       // запомнить нынешние силу и жёсткость
  virtual void force(std::vector<Six>& f) const = 0;                                          // прибавить силу
  virtual void resist(const std::vector<Six>& go, std::vector<Six>& f) const = 0;             // прибавить, насколько сила сопротивится сдвигу go
  virtual void block(std::vector<Block>& b) const = 0;                                        // прибавить жёсткость каждого неизвестного самого по себе
  virtual void keep(const std::vector<Unknown>& u) {}                                         // шаг принят: запомнить, что сдвинулось или порвалось
  virtual D energy() const = 0;                                                               // запасено, Дж
};
