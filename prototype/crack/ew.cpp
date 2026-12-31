#include "run.hpp"
int main(int c,char**v){
  const char k=v[1][0]; Matter m=k==(char)103?granite:k==(char)107?glass:k==(char)99?ice:k==(char)108?lead:iron; if(getenv("FIRM")){ m.firm=atof(getenv("FIRM"))*1e6f; m.leans=0; m.grinds=PLENTY; m.stays=1; } if(getenv("PRICE")) m.price*=atof(getenv("PRICE")); unsigned dice=c>2?atoi(v[2]):77123; D dt=c>3?atof(v[3])*1e-6:2e-5; float speed=c>4?atof(v[4]):11, fine=c>5?atof(v[5]):.035f;
  auto b=std::make_unique<Large>(); auto s=std::make_unique<Slow>(); Ball ball; ball.radius=.1f; ball.mass=33; ball.v={0,0,-speed}; ball.start={0,.32f,.12f+.1f+1e-5f};
  b->open(m,{.09f,.32f,.12f},{{0,0,.12f},fine,2*fine},dice); b->meet(ball); s->open();
  auto t0=Clock::now(); Event e{*s,*b,&ball}; double t=0; const double e0=b->energy(); D d=dt; double worst=0; double calm=0;
  while(t<4e-3 && calm<3e-4){ if(!e.step(d)){ e.failed++; d/=2; if(d<1e-7){ printf("застрял на %.3f мс\n",t*1e3); break;} continue; } t+=d; d=least(dt,d*2); calm=b->touched?0:calm+d; worst=std::max(worst,b->energy()/e0-1);
    if(getenv("EN")){ double mv=0,st=0; for(int i=0;i<b->blocks;i++){ mv+=b->block[i].moving(); st+=stored(b->m,b->block[i].whole,b->block[i].in)*b->block[i].volume; } V P=ball.v*ball.mass; for(int i=0;i<b->blocks;i++) P+=b->block[i].v*b->block[i].mass; D fmax=0; V fo; for(int i=0;i<b->touches;i++) fo+=b->touch[i].force; printf("  t %.0f мкс: шар %.0f Дж (%.2f м/с), тело движется %.0f, упруго %.0f, пружины %.0f, тепло %.0f, трение %.0f, импульс %.1f, сила %.0f кН, касаний %d\n",t*1e6,ball.energy(),ball.v.z,mv,st,b->book.springs,b->book.heat,b->book.rubbed,P.z,len(fo)/1e3,b->touches); }
    if(getenv("LOG")){ D sh; printf("  %.3f мс шар %.2f событий %d решений %d кусков %d энергия %.1f%%\n",t*1e3,ball.v.z,e.events,e.solves,b->pieces(sh),(b->energy()/e0-1)*100); } }
  if(getenv("LOG")) printf("растяжением %d, сдвигом %d\n",pullN,shearN);
  double ms=std::chrono::duration<double>(Clock::now()-t0).count()*1e3; D sh; const int p=b->pieces(sh); std::vector<double> big(b->blocks); double all=0; for(int i=0;i<b->blocks;i++) big[b->block[i].group]+=b->block[i].volume,all+=b->block[i].volume; std::sort(big.rbegin(),big.rend());
  D far=0; for(int q=0;q<b->seams;q++) for(int j=b->seam[q].first;j<b->seam[q].first+b->seam[q].count;j++) if(b->joint[j].whole()) far=most(far,len(b->apart(b->seam[q],b->joint[j].at_a,b->joint[j].at_b)));
  printf("проб %d по %.0f мкс, решений линейных %d по %.1f мс, взглядов %d по %.0f мкс\n",s->nA,s->tA/s->nA*1e6,s->nS,s->tS/s->nS*1e3,s->nL,s->tL/s->nL*1e6);
  printf("взгляд: откат %.0f, шар %.0f, силы %.0f мкс\n",s->tq[0]/s->nL,s->tq[1]/s->nL,s->tq[2]/s->nL);
  D dent=0; for(int i=0;i<b->blocks;i++) dent=most(dent,b->block[i].in.flowed);
  printf("%c %u: кусков %d (%.0f %.0f %.0f %.0f %%), рвано %d, решений %d, неудач %d, шар %.1f, энергия %.1f%% (макс +%.1f), целая точка до %.4f мм, течение %.3f, %.2f мс за %.0f мс\n",k,dice,p,100*big[0]/all,100*big[1]/all,100*big[2]/all,100*big[3]/all,e.events,e.solves,e.failed,ball.v.z,(b->energy()/e0-1)*100,worst*100,far*1e3,dent,t*1e3,ms);
}
