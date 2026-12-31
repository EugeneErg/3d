// Из чего сделано тело: основа и камни, раскиданные в ней. Однородное – основа без камней.
#pragma once
#include "matter.hpp"
namespace law {
struct Weld { D tears, price, clings; };  // граница двух веществ: прочность на отрыв, Па; работа трещины, Дж/м²; сдвиг без сжатия, Па
struct Mix {
  Matter base, inlay; Weld weld{}; D share = 0, size = 0;  // доля камней по объёму; поперечник камня, м
  constexpr Mix(const Matter& only) : base(only), inlay(only) {}
  constexpr Mix(const Matter& b, const Matter& i, Weld w, D share_, D size_) : base(b), inlay(i), weld(w), share(share_), size(size_) {}
  // Граница – слой основы, только слабее: упругость, трение и крошка у неё от основы.
  constexpr Matter glue() const { Matter g = base; if (share > 0) g.tears = weld.tears, g.price = weld.price, g.clings = weld.clings; return g; }
};
}
