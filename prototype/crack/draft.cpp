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
  Slow& s; Body& b; Ball& ball; int solves=0, failed=0, events=0; double fresh=0;
  // перегрузка точки: 1 – на пределе
  D load(const Seam& q, V at_a, const Body::Side& w, V gap) { const V f=w.pulls+gap*w.stay.at(len(gap)); const D t=dot(f,w.n); return w.grasp.load(t,len(f-w.n*t)); }
  // худшая грань
  int worst(D& top) { int at=-1; top=1; for(int k=0;k<b.seams;k++){ const Seam& q=b.seam[k]; if(!q.whole) continue; const auto w=b.sideOf(q); if(!(w.grasp.tears>0)) continue;
      const D l=load(q,q.at_a,w,b.apart(q,q.at_a,q.at_b)); if(l>top) top=l,at=k; } return at; }
  std::vector<int> over(int k, D top) { std::vector<int> r; const Seam& q=b.seam[k]; for(int j=q.first;j<q.first+q.count;j++) r.push_back(j); return r; }
  // порвать грань в нынешнем равновесии и запомнить это как начало шага: заживать нечему
  void tear(int k) { Seam& q=b.seam[k]; Block&a=b.block[q.a],&c=b.block[q.b]; const auto w=b.sideOf(q); const M3 turn=a.f(); q.whole=false; s.seam[0][k].whole=false;
    for(int j=q.first;j<q.first+q.count;j++){ Joint& p=b.joint[j]; p.gap=b.apart(q,p.at_a,p.at_b); p.hold(b.m,w.pulls,w.n,w.stay,w.grasp,turn,b.book,true); b.opened++; s.opened[0]++; b.eased=true; s.joint[0][j]=p;
      M3 da,dc; a.stretch(da,inverse(a.f())*p.gap,q.normal,p.area); c.stretch(dc,inverse(c.f())*p.gap,q.normal,p.area);
      a.settled=a.settled+da; c.settled=c.settled+dc; s.was[q.a].settled=s.was[q.a].settled+da; s.was[q.b].settled=s.was[q.b].settled+dc; } s.book[0]=s.book[0]; 
    for(int side=0;side<2;side++) (side?c:a).in.tip=s.was[side?q.b:q.a].in.tip=true; }
  static inline D over_[Body::maxSeams];
  int rounds=0;
  bool step(D dt) {
    B_=&ball; const Ball was=ball; v0_=ball.v; static V x0_; static D dt_; static Slow* S_; static Body* b_; static V y_; x0_=ball.moved; dt_=dt; S_=&s; b_=&b; y_=ball.v*dt; s.heavy=ball.mass/(dt*dt);
    s.again=false; bool first=true;
    s.fresh_=[]{ Ball& B=*B_; for(int r=0;r<12;r++){ B.moved=x0_+y_; B.v=v0_; b_->dt=dt_; b_->lean(); S_->yields(*b_); const V wrong=(B.v*dt_-y_)*S_->heavy; S_->recall(*b_,0); if(len(wrong)<1e-4f*S_->heavy*(len(v0_)+D(.01))*dt_) break; y_+=S_->gives*wrong; } B.moved=x0_+y_; B.v=v0_; };
    for(int round=0;round<400;round++) {
      Body* one[1]={&b}; if(first) s.take(one,1,nullptr); s.tried=0; s.stuck=s.broke=false; const bool ok=s.attempt(dt); first=false; solves++;
      if(!ok){ s.back(dt); ball=was; s.again=false; return false; }
      // на пределе; рвутся те, кто перегружен сильнее всех, с кем делит блок
      static D top[Body::maxBlocks]; for(int i=0;i<b.blocks;i++) top[i]=1; int found=0;
      for(int k=0;k<b.seams;k++){ const Seam& q=b.seam[k]; over_[k]=0; if(!q.whole) continue; const auto w=b.sideOf(q); if(!(w.grasp.tears>0)) continue; const D l=over_[k]=load(q,q.at_a,w,b.apart(q,q.at_a,q.at_b)); top[q.a]=most(top[q.a],l); top[q.b]=most(top[q.b],l); }
      static D wide_[Body::maxBlocks]; const int far=getenv("FAR")?atoi(getenv("FAR")):0; for(int g=0;g<far;g++){ for(int i=0;i<b.blocks;i++) wide_[i]=top[i]; for(int k=0;k<b.seams;k++) if(b.seam[k].whole){ const Seam&q=b.seam[k]; wide_[q.a]=most(wide_[q.a],top[q.b]); wide_[q.b]=most(wide_[q.b],top[q.a]); } for(int i=0;i<b.blocks;i++) top[i]=wide_[i]; }
      static int cut[Body::maxSeams]; for(int k=0;k<b.seams;k++) if(over_[k]>1&&over_[k]>=top[b.seam[k].a]&&over_[k]>=top[b.seam[k].b]) cut[found++]=k;
      if(!found){ s.again=false; ball.moved=x0_+y_; ball.v=y_*(1/dt); return true; }
      for(int i=0;i<found;i++) tear(cut[i]); events+=found; s.again=true; rounds++;
    }
    s.again=false; return true;
  }
};
int main(int c,char**v){
  const char k=v[1][0]; const Matter m=k=='g'?granite:k=='k'?glass:k=='c'?ice:k=='l'?lead:iron; unsigned dice=c>2?atoi(v[2]):77123; D dt=c>3?atof(v[3])*1e-6:2e-5; float speed=c>4?atof(v[4]):11, fine=c>5?atof(v[5]):.035f;
  auto b=std::make_unique<Large>(); auto s=std::make_unique<Slow>(); Ball ball; ball.radius=.1f; ball.mass=33; ball.v={0,0,-speed}; ball.start={0,.32f,.12f+.1f+1e-5f};
  b->open(m,{.09f,.32f,.12f},{{0,0,.12f},fine,2*fine},dice); b->meet(ball); s->open();
  auto t0=Clock::now(); Event e{*s,*b,ball}; double t=0; const double e0=b->energy(); D d=dt; double worst=0; double calm=0;
  while(t<4e-3 && calm<3e-4){ if(!e.step(d)){ e.failed++; d/=2; if(d<1e-7){ printf("застрял на %.3f мс\n",t*1e3); break;} continue; } t+=d; d=least(dt,d*2); calm=b->touched?0:calm+d; worst=std::max(worst,b->energy()/e0-1);
    if(getenv("EN")){ double mv=0,st=0; for(int i=0;i<b->blocks;i++){ mv+=b->block[i].moving(); st+=stored(b->m,b->block[i].whole,b->block[i].in)*b->block[i].volume; } V P=ball.v*ball.mass; for(int i=0;i<b->blocks;i++) P+=b->block[i].v*b->block[i].mass; D fmax=0; V fo; for(int i=0;i<b->touches;i++) fo+=b->touch[i].force; printf("  t %.0f мкс: шар %.0f Дж (%.2f м/с), тело движется %.0f, упруго %.0f, пружины %.0f, тепло %.0f, трение %.0f, импульс %.1f, сила %.0f кН, касаний %d\n",t*1e6,ball.energy(),ball.v.z,mv,st,b->book.springs,b->book.heat,b->book.rubbed,P.z,len(fo)/1e3,b->touches); }
    if(getenv("LOG")){ D sh; printf("  %.3f мс шар %.2f событий %d решений %d кусков %d энергия %.1f%%\n",t*1e3,ball.v.z,e.events,e.solves,b->pieces(sh),(b->energy()/e0-1)*100); } }
  if(getenv("LOG")) printf("растяжением %d, сдвигом %d\n",pullN,shearN);
  double ms=std::chrono::duration<double>(Clock::now()-t0).count()*1e3; D sh; const int p=b->pieces(sh); std::vector<double> big(b->blocks); double all=0; for(int i=0;i<b->blocks;i++) big[b->block[i].group]+=b->block[i].volume,all+=b->block[i].volume; std::sort(big.rbegin(),big.rend());
  D far=0; for(int q=0;q<b->seams;q++) for(int j=b->seam[q].first;j<b->seam[q].first+b->seam[q].count;j++) if(b->joint[j].whole()) far=most(far,len(b->apart(b->seam[q],b->joint[j].at_a,b->joint[j].at_b)));
  printf("проб %d по %.0f мкс, решений линейных %d по %.1f мс, взглядов %d по %.0f мкс\n",s->nA,s->tA/s->nA*1e6,s->nS,s->tS/s->nS*1e3,s->nL,s->tL/s->nL*1e6);
  D dent=0; for(int i=0;i<b->blocks;i++) dent=most(dent,b->block[i].in.flowed);
  printf("%c %u: кусков %d (%.0f %.0f %.0f %.0f %%), рвано %d, решений %d, неудач %d, шар %.1f, энергия %.1f%% (макс +%.1f), целая точка до %.4f мм, течение %.3f, %.2f мс за %.0f мс\n",k,dice,p,100*big[0]/all,100*big[1]/all,100*big[2]/all,100*big[3]/all,e.events,e.solves,e.failed,ball.v.z,(b->energy()/e0-1)*100,worst*100,far*1e3,dent,t*1e3,ms);
}
