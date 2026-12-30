#!/bin/bash
# После любой правки закона: все опыты сразу. Запускать из корня: prototype/law/tests/all.sh
# Границы – из измеренного (docs/core-law.md), а где его нет – из последней версии, которую смотрел автор.
set -u; at=$(mktemp -d); bad=0
for t in cubes press squeeze pull room; do ${CLANG:-clang++} -O3 -march=native -ffast-math -fno-finite-math-only -std=c++20 prototype/law/tests/$t.cpp -o $at/$t || exit 1; done
within() { if awk "BEGIN{exit !($2 >= $3 && $2 <= $4)}"; then echo "  верно  $1: $2"; else echo "  НЕТ    $1: $2, ждали $3–$4"; bad=1; fi; }
mean() { awk '{s+=$1; n++} END{print n ? s/n : -1}'; }
get() { sed -n "s/.*$1.*/\1/p"; }
echo "Удар шаром, гранит, шесть нарезок"
for v in 10 20; do for d in 77123 1234577 998877 5 111 2222; do $at/cubes $v .012 .02 g $d; done > $at/g$v; done
within "10 м/с, большой кусок, %" $(get 'кусков *[0-9]*: *\([0-9]*\)' < $at/g10 | mean) 80 100
within "20 м/с, большой кусок, %" $(get 'кусков *[0-9]*: *\([0-9]*\)' < $at/g20 | mean) 25 65
within "20 м/с, прямых шагов" $(get '× \([0-9]*\) =' < $at/g20 | mean) 300 2600
echo "Удар шаром, металл и резина, 20 м/с"; $at/cubes 20 .012 .02 ilr > $at/m
within "самое большое число кусков" $(get 'кусков *\([0-9]*\):' < $at/m | sort -n | tail -1) 1 1
within "вмятина в свинце, мм" $(grep свинец $at/m | get 'вмятина *\([-0-9.]*\)') 7 11
echo "Пресс: сжать на треть и отпустить"; $at/press > $at/p
within "резина распрямилась, мм" $(grep отпустили $at/p | tail -1 | get 'высота \([0-9.]*\)') 98 101
within "железо осталось смятым, мм" $(grep отпустили $at/p | head -1 | get 'высота \([0-9.]*\)') 70 78
echo "Сжатие и растяжение, наибольшее, МПа"
within "гранит сжать" $($at/squeeze g .01 10 0 | get 'наибольшее \([0-9.]*\)' | mean) 170 195
within "гранит растянуть" $($at/pull g .01 20 16.667 0 | get 'наибольшее \([0-9.]*\)' | mean) 10 15.5
within "сталь растянуть" $($at/pull i .012 .2 1666.7 0 | get 'наибольшее \([0-9.]*\)' | mean) 380 475
within "свинец растянуть" $($at/pull l .012 .2 1666.7 0 | get 'наибольшее \([0-9.]*\)' | mean) 12 17
echo "Лишняя энергия в комнате, % от броска"
for a in "0 20 0" "11 20 0" "11 40 0" "1 20 1" "22 10 2" "33 20 0" "3 20 1"; do within "пара, м/с, способ $a" $($at/room $a 4 0 | tail -1 | get 'прибавка \([-0-9.a-z]*\)') -1 1; done
rm -rf $at; [ $bad = 0 ] && echo "Всё сошлось." || { echo "Есть расхождения: страницы не обновлять."; exit 1; }
