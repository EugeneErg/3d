#include "run.hpp"
#include "prototype/law/measure.hpp"
int main(int c,char**v){ const char k=v[1][0]; const bool press_=c>2&&v[2][0]=='s'; const float grain=c>3?atof(v[3]):.01f;
 for(unsigned dice:{77123u,1234577u,998877u}){ const Matter m=k=='g'?granite:k=='k'?glass:k=='c'?ice:k=='l'?lead:iron; const D pace=(m.firm>m.tears?2e-5f:.2f), dt=m.firm>m.tears?.0166667f:.0083f; 
  auto b=std::make_unique<Large>(); auto s=std::make_unique<Slow>(); Event e{*s,*b,nullptr}; double top=0,at=0; D x=0; int fr=0,fail=0; bool gone=false; const float w=press_?.015f:.012f, h=press_?.03f:.08f; const double area=4*w*w; b->open(m,{w,h,w},{{0,0,0},grain,grain},dice); auto t0=Clock::now(); double e0=0,work=0,was=0; 
  Clutch lo,hi; Plate up,dn; 
  if(!press_){ hi.pace={0,pace,0}; b->clasp(lo,{0,-1,0}); b->clasp(hi,{0,1,0}); } else { up.at={0,2*h,0}; up.normal={0,-1,0}; up.pace=pace; up.slides=.2f; dn.at={0,0,0}; dn.normal={0,1,0}; dn.slides=.2f; b->meet(dn); b->meet(up); }
  s->open(); D d=dt; double t=0; while(!gone&&fr<4000){ const Clutch h0=hi; const Plate u0=up; if(!e.step(d)){ hi=h0; up=u0; d/=2; if(++fail>400||d<1e-9){ printf("застрял "); break; } continue; } t+=d; d=least(dt,d*2); fr++; V fo; double f; if(!press_) f=b->pulled(1).y; else { f=0; for(int i=0;i<b->touches;i++) if(b->touch[i].obstacle==1) f+=-b->touch[i].force.y; } x+=0; const double st=pace*t/(2*h); if(f/area>top) top=f/area,at=st; gone=press_?(st>.03||(f<top*area*.3&&top>1e6)):b->severed(); }
  D sh; printf("%c %s: наибольшее %.1f МПа при %.3f %%, конец при %.3f %%, кусков %d, рвано %d, неудач %d, шагов %d, %.0f мс, сужение %.0f %%\n",k,press_?"сжать":"растянуть",top/1e6,at*100,pace*t/(2*h)*100,b->pieces(sh),e.events,fail,fr,std::chrono::duration<double>(Clock::now()-t0).count()*1e3,(1-narrow(*b,{0,1,0}))*100); } }
