#pragma once
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#define private public
#define protected public
#include "prototype/law/stuffs.hpp"
#include "prototype/law/body.hpp"
#include "prototype/law/slow.hpp"
namespace law { D power(D x, D y) { return std::pow(x, y); } }
using namespace law; using Clock=std::chrono::steady_clock;
static bool tears_ = true; static Ball* B_; static V v0_;
static int pullN=0,shearN=0;
struct Event {
  Slow& s; Body& b; Ball* hits; int solves=0, failed=0, events=0, rounds=0;
  static inline D over_[Body::maxSeams];
  int tears() { static D top[Body::maxBlocks]; for(int i=0;i<b.blocks;i++) top[i]=1; int n=0;
    for(int k=0;k<b.seams;k++){ const D l=over_[k]=b.strained(b.seam[k]); top[b.seam[k].a]=most(top[b.seam[k].a],l); top[b.seam[k].b]=most(top[b.seam[k].b],l); }
    static int cut[Body::maxSeams]; for(int k=0;k<b.seams;k++) if(over_[k]>1&&over_[k]>=top[b.seam[k].a]&&over_[k]>=top[b.seam[k].b]) cut[n++]=k;
    for(int i=0;i<n;i++) b.tear(b.seam[cut[i]]); return n; }
  bool step(D dt) {
    Ball none; Ball& ball=hits?*hits:none; B_=&ball; const Ball was=ball; v0_=ball.v; static V x0_; static D dt_; static Slow* S_; static Body* b_; static V y_; x0_=ball.moved; dt_=dt; S_=&s; b_=&b; y_=ball.v*dt; s.heavy=hits?ball.mass/(dt*dt):0; s.again=false;
    s.fresh_=!hits?(void(*)())nullptr:[]{ Ball& B=*B_; for(int r=0;r<6;r++){ B.moved=x0_+y_; B.v=v0_; b_->dt=dt_; b_->lean(); S_->yields(*b_); const V wrong=(B.v*dt_-y_)*S_->heavy; S_->recall(*b_,0); if(len(wrong)<1e-4f*S_->heavy*(len(v0_)+D(.01))*dt_) break; y_+=S_->gives*wrong; } B.moved=x0_+y_; B.v=v0_; };
    int calm=0;
    for(int round=0;round<400;round++) {
      Body* one[1]={&b}; if(!round) s.take(one,1,nullptr); s.tried=0; s.stuck=s.broke=false; const bool ok=s.attempt(dt); solves++;
      if(!ok){ s.back(dt); ball=was; s.again=false; return false; }
      s.cracks0=b.book.cracks; const int learnt=b.learn(), torn=tears(); events+=torn; calm=torn?0:calm+1;
      s.adopt();
      if(!torn&&(!learnt||calm>8)){ s.again=false; ball.moved=x0_+y_; ball.v=y_*(1/dt); return true; }
      s.again=true; rounds++;
    }
    s.again=false; return true;
  }
};
