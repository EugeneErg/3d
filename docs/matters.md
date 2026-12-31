# Числа твёрдых веществ и откуда они
Код – `prototype/law/stuffs.hpp` (прежний – `prototype/one/matter.h`). «По памяти» – долг: найти измеренное. Источники читались в выдержках, не целиком, если не сказано иначе.

| Число | Сталь 1020, горячий прокат | Резина Treloar, 8 % серы | Гранит из Чантая, Китай | Стекло оконное | Лёд, −10 °C | Раствор |
|---|---|---|---|---|---|---|
| Жёсткость на растяжение | 205 ГПа, по памяти | 0,81 МПа (сдвиг 0,27) [2] | 40,7 ГПа [4] | 72 ГПа [6] | 9,3 ГПа [8] | 2,05 ГПа [10] |
| Поперечное сжатие | 0,29 [12] | из объёмной 1 695 МПа [3] | 0,23 [4] | 0,22 [6] | 0,33, по памяти | 0,2, по памяти |
| Плотность, кг/м³ | 7 870 [12] | 970, по памяти | 2 790 [4] | 2 500 [6] | 917 | 2 000 [11] |
| Предел текучести | 260 МПа, по памяти; справочники дают 240–275 [12] | – | – | – | – | – |
| Упрочнение | 737 МПа · ε^0,19 [1] | предел цепей 85,91 [2] | – | – | – | – |
| Тянется до разрыва, ln | 0,96 [1] | – | – | – | – | – |
| Прочность на разрыв | – | 24 МПа на исходную площадь при 8,5 раза, другая резина [5] | 12,5 МПа [4] | 41 МПа [6] | 1,43 МПа [9] | 2,00 МПа [10] |
| Вязкость разрушения, МПа·√м | – | – | 1,60 [4] | 0,75 [7] | 0,1 [9] | 0,44 [10] |
| Работа трещины, Дж/м² | 10⁵, по памяти | 10⁴, по памяти | 60, вывод | 7,4, вывод | 1,0, вывод | 90, вывод |
| Держит сжатый образец | – | – | 183 МПа [4] | 1 000 МПа, по памяти | 12 МПа, середина из 5–25 [9] | 16,6 МПа [10] |
| Разброс прочности, Weibull | – | 20, по памяти | 11; у другого гранита 9,6–13 [13] | 7, по памяти | 5 [9] | 6 [14] |
| Усталость | – | 20, по памяти | 38 [15] | 16 [7] | 21, по памяти | 30, по памяти |
| Трение | 0,6 | 0,8 | 0,7 | 0,5 | 0,1 | 0,7 – всё по памяти |
| Твёрдость | 1,15 ГПа [12] | – | – | – | – | – |

Работа трещины = вязкость² · (1 − ν²) / E (Irwin, 1957).

## Что должно получиться в пробе
| | Растянуть | Сжать |
|---|---|---|
| Сталь | 380–475 МПа [12] | бочка, не рвётся |
| Резина | 5,8 МПа при 7,6 раза – закон Gent по точкам Treloar [2] | – |
| Гранит | 12,5 МПа | 183 МПа [4] |
| Стекло | 41 МПа, изгиб | – |
| Лёд | 0,7–3,1 МПа | 5–25 МПа [9] |
| Раствор | 2,0 МПа | 16,6 МПа [10] |

Сжатие камня, льда и раствора с шага 3 – не проверка: прочность на сжатие стала числом вещества.

## Источники
1. Dowling, Mechanical Behavior of Materials, 4-е изд., таблица 4.6 (строка таблицы видна в выдаче поиска).
2. Lopez-Pamies, [A new I1-based hyperelastic model](https://www.researchgate.net/publication/240445453_A_new_I_1_-based_hyperelastic_model_for_rubber_elastic_materials), таблица 1: закон Gent по точкам Treloar, 1944.
3. [arXiv 2612.13813](https://arxiv.org/pdf/2612.13813), сжимаемость по Copeland, 1948.
4. [Опыты с гранитом](https://pdfs.semanticscholar.org/ff0c/ac3e31df0a0c4218dcb997bf38c65e3175c1.pdf), таблицы 1 и 3: все числа одного камня.
5. [Патент US 6335407](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/6335407), таблица 2.
6. [Pilkington, ATS-129](https://www.pilkington.com/-/media/pilkingtonredesign/downloads/usa/architectural/technical-bulletins/ats-129---properties-of-soda-lime-silica-float-glass.pdf).
7. [LS-DYNA, 2017](https://www.dynalook.com/conferences/11th-european-ls-dyna-conference/materials-laminated-glass/a-new-failure-criterion-for-laminated-safety-glass).
8. Schulson и Duval, 2009, по [arXiv 2205.05219](https://arxiv.org/pdf/2205.05219).
9. Petrovic, 2003, [Mechanical properties of ice and snow](https://doi.org/10.1023/A:1021134128038).
10. Guccione и др., 2025, [таблица 1](https://d-nb.info/1387889982/34): тот самый раствор, из которого шары.
11. [Та же работа](https://link.springer.com/article/10.1007/s00603-025-04937-3): плотность, пол – плита из бетона с волокном.
12. [MatWeb, 1020](https://www.matweb.com/search/datasheet_print.aspx?matguid=b58ee61a3745453a9232f7864abba74f), [другая плавка](https://www.matweb.com/search/datasheet.aspx?matguid=ac54866df849406fa1a8a9d24e7f4d95), [MakeItFrom](https://www.makeitfrom.com/material-properties/Hot-Rolled-1020-Carbon-Steel).
13. [Rosa Porriño](https://www.mdpi.com/2073-4352/16/10/671): другой гранит, 10–12 МПа на изгиб.
14. Buzzi, Guccione и др., 2021, [сборник RSS](https://rss2021.sciencesconf.org/data/pages/RSS2021_proceedings.pdf), таблица 1: разброс силы 5,3–6,5.
15. [Appl. Sci. 2020](https://doi.org/10.3390/app10062175): 38 ± 8 в пробе на раскалывание.
16. [FHWA-HRT-04-097, таблица 15](https://www.fhwa.dot.gov/publications/research/safety/04097/sec1x0.cfm): южная сосна вдоль и поперёк волокон; значения при влажности 12 % посчитаны из подгонок.
17. [Wood Sci. Technol. 2024](https://link.springer.com/article/10.1007/s00226-024-01595-6): работа разрыва вдоль волокон, ель 221, берёза 656 Дж/м².
18. Работа разрыва поперёк волокон: [обзор в EFM, 2024](https://diva-portal.org/smash/get/diva2:1848739/FULLTEXT01.pdf) 1–20 кДж/м², ель ситхинская 16; [Leiden, 1976](https://repository.naturalis.nl/pub/508217/LBS1976003001015.pdf) она же 18; распилом: бук 3,6, ель 2,9 ([BioResources](https://bioresources.cnr.ncsu.edu/resources/fracture-toughness-and-shear-yield-strength-determination-for-two-selected-species-of-central-european-provenance/)). Выдержки.
19. Изгиб южной сосны, 12 %: 88 (ладанная), 90, 100 (болотная), 112 МПа (Эллиота); сжатие вдоль 49–58. Wood Handbook, гл. 5, через [пересказ](https://builderology.com/wood-species/southern-yellow-pine/): сам справочник не открылся.
22. [Sadhana, 2011](https://www.ias.ac.in/article/fulltext/sadh/036/02/0193-0208): раствор CM-II – сжатие 46,0, модуль 25,5 ГПа, растяжение 2,38 МПа (на другом образце 1,94), работа трещины 72,3 Дж/м²; гранит 9,05 МПа и 76,8 Дж/м²; граница раствора с шершавым камнем 0,34 и 0,56 МПа, 1,9 и 2,9 Дж/м²; сдвиг границы 0,79–2,79 МПа.
20. Камни на изгиб крепче, чем на прямой разрыв, в 1,35–2,3 раза: [AMR 891–892](https://www.scientific.net/AMR.891-892.863.pdf), выдержка.
21. Сжатие вдоль волокон после наибольшей силы: [ель, 2015](https://link.springer.com/content/pdf/10.1007/s00107-015-1004-z.pdf) – падает примерно на 20 % и держится полкой; [ель, пихта, сосна Канады](https://www.researchgate.net/publication/369271781) – остаётся 30–70 %; [Poulsen и др., 1997](https://www.sciencedirect.com/science/article/abs/pii/S0167663696000439) – складка расходится при постоянной силе. Выдержки.
