// Из чего сделано тело: основа и камни, раскиданные в ней. Однородное – основа без камней.
#pragma once
#include "matter.hpp"
namespace law {
struct Weld { D tears, price, clings, slips = 0, rubs = 0; };  // граница двух веществ: прочность на отрыв, Па; работа трещины, Дж/м²; сдвиг без сжатия, Па; работа, пока скользит, Дж/м², 0 – рвётся сразу; трение, 0 – как у того, во что залито
// Граница – слой того, во что залито, только слабее: упругость, трение и крошка у неё от него.
constexpr Matter welded(const Matter& base, const Weld& w) { Matter g = base; g.tears = w.tears; g.price = w.price; g.clings = w.clings; g.slips = w.slips; if (w.rubs > 0) g.rubs = w.rubs; return g; }
struct Mix {
  Matter base, inlay; Weld weld{}; D share = 0, size = 0;  // доля камней по объёму; поперечник камня, м
  constexpr Mix(const Matter& only) : base(only), inlay(only) {}
  constexpr Mix(const Matter& b, const Matter& i, Weld w, D share_, D size_) : base(b), inlay(i), weld(w), share(share_), size(size_) {}
  constexpr Matter glue() const { return share > 0 ? welded(base, weld) : base; }
};
}
