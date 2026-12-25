// Where does a stiff body break? Sound crosses it many times during a blow, so the stress is the static one:
// solve the equilibrium once, at the moment of the blow (Mueller et al. 2001).
// The body is a lattice of its pieces joined by beams with the real Young's modulus.
#pragma once
#include "body.hpp"

namespace stiff {

template <int MaxPieces, int MaxBonds>
class StressSolver {
 public:
  struct Load { Vec3 force, torque; };
  int count = 0, bonds = 0;
  Vec3 place[MaxPieces];
  Load load[MaxPieces];
  struct Beam { int a, b; Vec3 centre, normal; real stretch, shear, bend, twist, area; } beam[MaxBonds];

  int add(Vec3 at) { place[count] = at; load[count] = {}; return count++; }
  void join(int a, int b, const Bond& s, real young) {
    real reach = max(abs(dot(place[b] - place[a], s.normal)), real(1e-3)), i = s.area * s.area / real(12.566);
    beam[bonds++] = {a, b, s.centre, s.normal, young * s.area / reach, real(0.4) * young * s.area / reach, young * i / reach,
                     real(0.8) * young * i / reach, s.area};
  }

  // Conjugate gradients; a free body is fine as long as the loads are in balance.
  void solve(int iterations) {
    real rr = 0;
    diagonal();
    for (int i = 0; i < count; i++) {
      u[i] = {};
      r[i] = load[i];
      z[i] = {r[i].force * inverseMove[i], r[i].torque * inverseTurn[i]};
      p[i] = z[i];
      rr += dot(r[i].force, z[i].force) + dot(r[i].torque, z[i].torque);
    }
    real start = rr;
    for (int k = 0; k < iterations && rr > start * real(1e-8) && rr > 0; k++) {
      multiply();
      real pq = 0;
      for (int i = 0; i < count; i++) pq += dot(p[i].force, q[i].force) + dot(p[i].torque, q[i].torque);
      if (pq <= 0) break;
      real a = rr / pq, next = 0;
      for (int i = 0; i < count; i++) {
        u[i].force += p[i].force * a; u[i].torque += p[i].torque * a;
        r[i].force = r[i].force - q[i].force * a; r[i].torque = r[i].torque - q[i].torque * a;
        z[i] = {r[i].force * inverseMove[i], r[i].torque * inverseTurn[i]};
        next += dot(r[i].force, z[i].force) + dot(r[i].torque, z[i].torque);
      }
      real b = next / rr;
      rr = next;
      for (int i = 0; i < count; i++) p[i] = {z[i].force + p[i].force * b, z[i].torque + p[i].torque * b};
    }
  }

  // Greatest tension in the beam: pull + bending + shear (largest principal stress).
  real tension(int k) const {
    const Beam& s = beam[k];
    Vec3 move, turn;
    strain(s, u, move, turn);
    real pull = dot(move, s.normal);
    Vec3 slide = move - s.normal * pull;
    real spin = dot(turn, s.normal);
    Vec3 bend = turn - s.normal * spin;
    real edge = real(0.4775) * sqrt(s.area), i  /* exact for a square section */ = s.area * s.area / real(12.566);
    real normal = s.stretch * pull / s.area + s.bend * length(bend) * edge / i;
    real shear = s.shear * length(slide) / s.area + s.twist * abs(spin) * edge / (2 * i);
    return normal / 2 + sqrt(normal * normal / 4 + shear * shear);
  }
  void cut(int k) { beam[k].stretch = beam[k].shear = beam[k].bend = beam[k].twist = 0; }

 private:
  void strain(const Beam& s, const Load* x, Vec3& move, Vec3& turn) const {
    move = x[s.b].force + cross(x[s.b].torque, s.centre - place[s.b]) - x[s.a].force - cross(x[s.a].torque, s.centre - place[s.a]);
    turn = x[s.b].torque - x[s.a].torque;
  }
  void multiply() {
    for (int i = 0; i < count; i++) q[i] = {};
    for (int k = 0; k < bonds; k++) {
      const Beam& s = beam[k];
      if (s.stretch <= 0) continue;
      Vec3 move, turn;
      strain(s, p, move, turn);
      Vec3 f = move * s.shear + s.normal * (dot(move, s.normal) * (s.stretch - s.shear));
      Vec3 m = turn * s.bend + s.normal * (dot(turn, s.normal) * (s.twist - s.bend));
      q[s.b].force += f; q[s.b].torque += m + cross(s.centre - place[s.b], f);
      q[s.a].force = q[s.a].force - f; q[s.a].torque = q[s.a].torque - m - cross(s.centre - place[s.a], f);
    }
  }
  void diagonal() {
    for (int i = 0; i < count; i++) inverseMove[i] = inverseTurn[i] = 0;
    for (int k = 0; k < bonds; k++) {
      const Beam& s = beam[k];
      const int ends[2] = {s.a, s.b};
      for (int e : ends) {
        Vec3 d = s.centre - place[e];
        inverseMove[e] += (s.stretch + 2 * s.shear) / 3;
        inverseTurn[e] += (2 * s.bend + s.twist) / 3 + dot(d, d) * s.stretch / 2;
      }
    }
    for (int i = 0; i < count; i++) {
      inverseMove[i] = inverseMove[i] > 0 ? 1 / inverseMove[i] : 0;
      inverseTurn[i] = inverseTurn[i] > 0 ? 1 / inverseTurn[i] : 0;
    }
  }

  Load u[MaxPieces], r[MaxPieces], z[MaxPieces], p[MaxPieces], q[MaxPieces];
  real inverseMove[MaxPieces], inverseTurn[MaxPieces];
};

}  // namespace stiff
