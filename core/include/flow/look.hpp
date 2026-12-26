// Pictures of pieces: the skin of each is found once, in its own frame, and goes with it until something sets on it or melts off.
#pragma once
#include "surface.hpp"

namespace flow {

class Look {
 public:
  static constexpr int most = 600000;
  void close() { for (Seen& s : seen) s = Seen{}; count = 0; }

  // `corner(place, normal, own place, substance, parcel)`: three for each triangle.
  template <class Corner>
  void draw(const Grid& g, const Matter& m, Rigid& r, Surface& surface, Corner&& corner) {
    bool listed = false;
    int tries = 0;
    for (int p = 0; p < r.pieces; p++) {
      const Piece& q = r.piece[p];
      if (!q.used || seen[p].version == q.version) continue;
      if (seen[p].version && q.count > 3000 && tries++) continue;  // great ones one at a time
      if (!listed) { r.list(g, m); listed = true; group(m, r); }
      if (count + 60000 > most) { pack(r); if (count + 60000 > most) break; }
      find(g, m, r, surface, p);
    }
    for (int p = 0; p < r.pieces; p++) {
      const Piece& q = r.piece[p];
      if (!q.used || !seen[p].version) continue;
      const Mat3 f = q.turn.matrix();
      for (int k = seen[p].from; k < seen[p].from + seen[p].count; k++) corner(q.now + f * (point[k].at - q.rest), f * point[k].normal, point[k].at, point[k].what, point[k].parcel);
    }
  }

 private:
  struct Seen { int version = 0, from = 0, count = 0; } seen[Rigid::most];
  struct Point { Vec3 at, normal; int what, parcel; } point[most];
  int count = 0, first[Rigid::most], follow[Matter::most];

  void group(const Matter& m, const Rigid& r) { for (int p = 0; p < r.pieces; p++) first[p] = -1; for (int i = 0; i < m.count; i++) if (const int p = m.parcel[i].piece) follow[i] = first[p - 1], first[p - 1] = i; }
  void pack(const Rigid& r) {
    int to = 0;
    for (;;) {  // in the order they lie
      int next = -1;
      for (int p = 0; p < r.pieces; p++) if (r.piece[p].used && seen[p].count && seen[p].from >= to && (next < 0 || seen[p].from < seen[next].from)) next = p;
      if (next < 0) break;
      for (int k = 0; k < seen[next].count; k++) point[to + k] = point[seen[next].from + k];
      seen[next].from = to; to += seen[next].count;
      if (!seen[next].count) break;
    }
    count = to;
  }
  void find(const Grid& g, const Matter& m, const Rigid& r, Surface& surface, int p) {
    const Piece& q = r.piece[p];
    const Mat3 f = q.turn.matrix();
    Vec3 lo = {1e9f, 1e9f, 1e9f}, hi = lo * real(-1);
    unsigned kinds = 0;
    for (int i = first[p]; i >= 0; i = follow[i]) { const Parcel& b = m.parcel[i]; kinds |= 1u << b.what; for (int a = 0; a < 3; a++) lo[a] = stiff::min(lo[a], b.rest[a]), hi[a] = stiff::max(hi[a], b.rest[a]); }
    const Vec3 rim = Vec3{1, 1, 1} * (g.h * real(0.8));
    lo = lo - rim; hi = hi + rim;
    const Vec3 size = hi - lo;
    real s = g.h / 3;
    while ((size.x / s + 4) * (size.y / s + 4) * (size.z / s + 4) > Surface::most) s *= real(1.2);
    seen[p] = {q.version, count, 0};
    for (int k = 0; k < m.substances; k++) if (kinds >> k & 1) {
      Point three[3];
      int n = 0;
      surface.draw(lo, size, s, g.h, false, [&](auto&& add) { for (int i = first[p]; i >= 0; i = follow[i]) if (m.parcel[i].what == k) add(m.parcel[i].rest, m.volume(m.parcel[i])); },
        [&](Vec3& x, Vec3& normal) { settle(g, m, r, p, k, f, x, normal); },
        [&](Vec3 x, Vec3 normal) {
          three[n++] = {x, normal, k, -1};
          if (n < 3) return;
          n = 0;
          const Vec3 c = cross(three[1].at - three[0].at, three[2].at - three[0].at);
          const real l = length(c);
          if (l < real(1e-12) || count + 3 > most) return;
          for (Point& t : three) {
            if (dot(t.normal, c) < real(0.85) * l) t.normal = c * (1 / l);  // over an edge light breaks
            t.parcel = nearest(g, m, r, p, q.now + f * (t.at - q.rest), k);
            point[count++] = t;
          }
        });
    }
    seen[p].count = count - seen[p].from;
  }
  int nearest(const Grid& g, const Matter& m, const Rigid& r, int p, Vec3 x, int what) const {
    int best = first[p];
    real far = 1e30f;
    r.about(g, x, [&](int o) { if (m.parcel[o].piece != p + 1 || m.parcel[o].what != what) return; const Vec3 d = m.parcel[o].x - x; if (dot(d, d) < far) far = dot(d, d), best = o; });
    return best;
  }
  // Where the skin is as it was made, it is known better than parcels tell.
  void settle(const Grid& g, const Matter& m, const Rigid& r, int p, int what, const Mat3& f, Vec3& x, Vec3& normal) const {
    struct Plane { Vec3 n; real off = 0, weight = 0; } plane[4];
    int planes = 0;
    const Piece& q = r.piece[p];
    auto meet = [&](Vec3 n, real off, real w) {
      int k = 0;
      while (k < planes && dot(plane[k].n, n) < real(0.7) * length(plane[k].n)) k++;
      if (k == 4) return;
      if (k == planes) planes++;
      plane[k].n += n * w; plane[k].off += off * w; plane[k].weight += w;
    };
    r.about(g, q.now + f * (x - q.rest), [&](int o) {
      const Parcel& b = m.parcel[o];
      if (b.piece != p + 1 || b.what != what || (b.skin != 1 && b.skin != 3)) return;
      const Vec3 d = x - b.rest;
      const real u = 1 - dot(d, d) / (g.h * g.h * real(0.81));
      if (u <= 0) return;
      const real w = u * u * u;
      if (b.skin == 1) { const real l = length(b.out); if (l > 0) { const Vec3 n = b.out * (1 / l); meet(n, dot(n, d) - l, w); } return; }
      for (int a = 0; a < 3; a++) if (b.out[a] != 0) { Vec3 n; n[a] = b.out[a] > 0 ? real(1) : real(-1); meet(n, d[a] * n[a] - abs(b.out[a]), w); }
    });
    Vec3 to;
    for (int k = 0; k < planes; k++) {
      const real off = plane[k].off / plane[k].weight;
      if (abs(off) > g.h * real(0.45)) continue;
      const Vec3 n = plane[k].n * (1 / length(plane[k].n));
      x += n * -off; to += n;
    }
    const real l = length(to);
    if (l > real(0.5)) normal = to * (1 / l);
  }
};

}  // namespace flow
