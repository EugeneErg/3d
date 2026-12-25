// Вода «Одного мира»: частица — кусочек воды, сетка следит, чтобы вода не сжималась. Твёрдые частицы мира входят в то же давление своей массой и объёмом.
#include <wasm_simd128.h>
#define E __attribute__((visibility("default")))
#define MP 140000
#define SX 50
#define SY 38
#define SZ 32
#define NC (SX*SY*SZ)
#define MS 7000
typedef float F;
#define SQ __builtin_sqrtf
#define AB __builtin_fabsf
#define FL(x) ((int)(x))
static inline F mn(F a,F b){return a<b?a:b;} static inline F mx(F a,F b){return a>b?a:b;} static inline F cl(F x,F a,F b){return x<a?a:x>b?b:x;}
E F px[MP*3],pT[MP],pl[MP]; E unsigned short OUT[MP*4]; static F pv[MP*3],pc[MP*9],fo[MP],tx[MP*3],tv[MP*3],tc[MP*9],tf[MP],tt[MP],tl[MP]; static int cs[NC+1],ci[MP];
static F T2[3][NC*2+8],G[3][NC],W[3][NC],S[3][NC],B[3][NC],q[NC],dv[NC],rh[NC],Gi[3][NC],Gu[3][NC],Sm[3][NC],Sv[3][NC],fc[NC],gp[NC],gq[NC],hc[NC],ht[NC]; static int fl[NC];
E F PL[8]; /* планета: центр xyz, радиус, GM; открытая сцена */ E F ST[16]; E F WT[4]; /* температура и теплоёмкость стенок */ E F EV[8*64];
E F HAND[8]; /* рука: место, скорость, радиус, включена */ E F sx[MS*3],sv[MS*3],sm[MS],sh[MS],sc[MS],dx[MS*3],dw[MS*3]; E int sk[MS],sg[MS]; static unsigned char wet[MS];
static int np=0,NX,NY,NZ; static F H,r0=8; static unsigned rs=77123; static F rnd(){rs^=rs<<13;rs^=rs>>17;rs^=rs<<5;return (rs&0xffffff)/16777216.f;}
#define I(i,j,k) ((i)+SX*((j)+SY*(k)))
#define CV 3.f
static float TB=2.9f; /* зависит от давления пара над водой */
#define LAT 22.f
#define TF 1.5f /* замерзание */
#define LFZ 3.25f /* теплота плавления: как у настоящей воды, в 6,8 раза меньше теплоты пара */
#define ICE 1
#ifndef LVL
#define LVL .25f
#endif
#ifndef VIS
#define VIS .035f
#define STL .9f
#define THR .05f
#endif
#define ANC 2 /* примёрз к стенке */
#define NEW 4 /* только что застыл: срастается со льдом рядом */
#define FIX 8 /* глыба держится за стенку и стоит */
static unsigned char fz[MP],tz[MP]; static int id[MP],ti[MP]; static int nid=1;
E int count(){return np;}
E void reset(int a,int b,int c,F h){NX=a;NY=b;NZ=c;H=h;np=0;for(int i=0;i<NC;i++)q[i]=0;}
static void one(F x,F y,F z,F vx,F vy,F vz,F T){if(np>=MP||x<.02f*H||y<.02f*H||z<.02f*H||x>(NX-.02f)*H||y>(NY-.02f)*H||z>(NZ-.02f)*H)return;int e=np*3;px[e]=x;px[e+1]=y;px[e+2]=z;pv[e]=vx;pv[e+1]=vy;pv[e+2]=vz;for(int d=0;d<9;d++)pc[np*9+d]=0;fo[np]=0;pT[np]=T;pl[np]=0;fz[np]=0;id[np]=0;np++;}
E void fill(F ax,F ay,F az,F bx,F by,F bz,F vy,F T){F s=H*.5f;int a=(int)((bx-ax)/s+.01f),b=(int)((by-ay)/s+.01f),c=(int)((bz-az)/s+.01f);for(int k=0;k<c;k++)for(int j=0;j<b;j++)for(int i=0;i<a;i++)one(ax+(i+.25f+.5f*rnd())*s,ay+(j+.25f+.5f*rnd())*s,az+(k+.25f+.5f*rnd())*s,0,vy,0,T);}
E void ball(F x,F y,F z,F r,F vx,F vy,F vz,F T){F s=H*.5f;int m=(int)(r/s)+1;for(int k=-m;k<=m;k++)for(int j=-m;j<=m;j++)for(int i=-m;i<=m;i++){F a=(i+.4f*(rnd()-.5f))*s,b=(j+.4f*(rnd()-.5f))*s,c=(k+.4f*(rnd()-.5f))*s;if(a*a+b*b+c*c<=r*r)one(x+a,y+b,z+c,vx,vy,vz,T);}}
// n кусочков в клетке вокруг точки: так тает лёд и оседает пар
E void drops(F x,F y,F z,F vx,F vy,F vz,F T,F m){F v=m/(H*H*H)*r0;int n=(int)(v+rnd());F r=.5f;for(int i=0;i<n;i++)one(cl(x+(rnd()-.5f)*r,.03f*H,(NX-.03f)*H),cl(y+(rnd()-.5f)*r,.03f*H,(NY-.03f)*H),cl(z+(rnd()-.5f)*r,.03f*H,(NZ-.03f)*H),vx,vy,vz,T);}
static void kill(int p){np--;if(p==np)return;for(int d=0;d<3;d++){px[p*3+d]=px[np*3+d];pv[p*3+d]=pv[np*3+d];}for(int d=0;d<9;d++)pc[p*9+d]=pc[np*9+d];fo[p]=fo[np];pT[p]=pT[np];pl[p]=pl[np];fz[p]=fz[np];id[p]=id[np];}
static inline int cell(F*x){F iH=1/H;return I(FL(cl(x[0]*iH,0,NX-1)),FL(cl(x[1]*iH,0,NY-1)),FL(cl(x[2]*iH,0,NZ-1)));}
// показ между шагами: кусочек летит дальше с той же скоростью, поэтому вода на экране движется без рывков
E void view(F t){F L[3]={NX*H,NY*H,NZ*H};for(int p=0;p<np;p++)for(int c=0;c<3;c++)OUT[p*4+c]=(unsigned short)(cl((px[p*3+c]+pv[p*3+c]*t)/L[c],0,1)*65535);}
E void sorti(){int n=NC;for(int i=0;i<=n;i++)cs[i]=0;for(int p=0;p<np;p++){int c=cell(px+p*3);ci[p]=c;cs[c+1]++;}for(int i=0;i<n;i++)cs[i+1]+=cs[i];
 for(int p=0;p<np;p++){int o=cs[ci[p]]++;for(int d=0;d<3;d++){tx[o*3+d]=px[p*3+d];tv[o*3+d]=pv[p*3+d];}for(int d=0;d<9;d++)tc[o*9+d]=pc[p*9+d];tf[o]=fo[p];tt[o]=pT[p];tl[o]=pl[p];tz[o]=fz[p];ti[o]=id[p];}
 for(int p=0;p<np*3;p++){px[p]=tx[p];pv[p]=tv[p];}for(int p=0;p<np*9;p++)pc[p]=tc[p];for(int p=0;p<np;p++){fo[p]=tf[p];pT[p]=tt[p];pl[p]=tl[p];fz[p]=tz[p];id[p]=ti[p];}}
static F pld(F x,F y,F z,F*n){F a=x-PL[0],b=y-PL[1],c=z-PL[2],l=SQ(a*a+b*b+c*c);n[0]=a/l;n[1]=b/l;n[2]=c/l;return l-PL[3];}
static const int O[8]={0,1,SX,SX+1,SX*SY,SX*SY+1,SX*SY+SX,SX*SY+SX+1};
static inline int tri(int c,F*x,F*w){F iH=1/H,a=c==0?cl(x[0]*iH,0,NX-.001f):cl(x[0]*iH-.5f,0,NX-1.001f),b=c==1?cl(x[1]*iH,0,NY-.001f):cl(x[1]*iH-.5f,0,NY-1.001f),d=c==2?cl(x[2]*iH,0,NZ-.001f):cl(x[2]*iH-.5f,0,NZ-1.001f);int i=FL(a),j=FL(b),k=FL(d);a-=i;b-=j;d-=k;for(int m=0;m<8;m++)w[m]=((m&1)?a:1-a)*((m>>1&1)?b:1-b)*((m>>2)?d:1-d);return I(i,j,k);}
// мгновенная заморозка: всё тепло отняли разом, каждый кусочек застыл там, где был
E void chill(F T){for(int p=0;p<np;p++){pT[p]=T;pl[p]=0;fz[p]=ICE|NEW;id[p]=0;}}
// кубик льда со своим номером глыбы
E void iceb(F x,F y,F z,F h,F T){int a=np,m=(int)(h/(H*.5f)+.5f);F s=H*.5f;nid++;for(int k=0;k<m*2;k++)for(int j=0;j<m*2;j++)for(int i=0;i<m*2;i++)one(x+(i-m+.5f)*s,y+(j-m+.5f)*s,z+(k-m+.5f)*s,0,0,0,T);for(int p=a;p<np;p++){fz[p]=ICE;id[p]=NC+nid;}}
// вычерпать сверху долю воды
E int scoop(F part){int liq=0;static int hs[1024];F lo=1e30f,hi=-1e30f;for(int i=0;i<1024;i++)hs[i]=0;for(int p=0;p<np;p++)if(!(fz[p]&ICE)){F n[3],d=pld(px[p*3],px[p*3+1],px[p*3+2],n);tf[p]=d;lo=mn(lo,d);hi=mx(hi,d);liq++;}if(!liq)return 0;F k=1023.f/(hi-lo+1e-6f);for(int p=0;p<np;p++)if(!(fz[p]&ICE))hs[(int)((tf[p]-lo)*k)]++;
 int want=(int)(liq*part),i=1023,c=0;while(i>=0&&c<want)c+=hs[i--];F cut=lo+(i+1)/k;int was=np;for(int p=np-1;p>=0;p--)if(!(fz[p]&ICE)){F n[3];if(pld(px[p*3],px[p*3+1],px[p*3+2],n)>=cut)kill(p);}return was-np;}
E void still(){for(int i=0;i<np*3;i++)pv[i]=0;for(int i=0;i<np*9;i++)pc[i]=0;}
// твёрдая частица занимает кубик со стороной 1.01: сколько его попало в каждую клетку (c=3) или грань. Так тело сплошное на любой сетке
#define BS 1.01f
static int bx(int c,F*x,int*id,F*w){F iH=1/H,lo[3],hi[3];int a[3],b[3],mxn[3]={NX,NY,NZ};for(int d=0;d<3;d++){F s=d==c?.5f:0;lo[d]=(x[d]-BS/2)*iH+s;hi[d]=(x[d]+BS/2)*iH+s;a[d]=FL(mx(lo[d],0));b[d]=FL(mx(hi[d],0));int m=mxn[d]-(d==c?0:1);if(b[d]>m)b[d]=m;if(a[d]>m)a[d]=m;}
 int n=0;F t=0;for(int k=a[2];k<=b[2];k++)for(int j=a[1];j<=b[1];j++)for(int i=a[0];i<=b[0];i++){F v=(mn(hi[0],i+1)-mx(lo[0],i))*(mn(hi[1],j+1)-mx(lo[1],j))*(mn(hi[2],k+1)-mx(lo[2],k));if(v<=0||n>=63)continue;id[n]=I(i,j,k);w[n++]=v;t+=v;}if(t>0)for(int q=0;q<n;q++)w[q]/=t;return n;}
static unsigned char ty[NC];static int wetc(int e){int R=H<.8f?2:1;for(int d=-R;d<=R;d++){int q[3]={e+d,e+d*SX,e+d*SX*SY};for(int c=0;c<3;c++)if(q[c]>=0&&q[c]<NC&&ty[q[c]]==1)return 1;}return 0;}
// притяжение от всех масс бака (вода и тела), собранных в блоки 4x4x4
#define BB 13
static F bm[BB*BB*BB*4]; static int nblk; static F bl[BB*BB*BB][4];
static void pullb(F x,F y,F z,F*g,F GN){g[0]=g[1]=g[2]=0;F s=4*H*H*4;for(int b=0;b<nblk;b++){F a=bl[b][0]-x,c=bl[b][1]-y,d=bl[b][2]-z,r=a*a+c*c+d*d+s,k=GN*bl[b][3]/(r*SQ(r));g[0]+=k*a;g[1]+=k*c;g[2]+=k*d;}}
static F gn[6*6*6*3+9];
static int cid[NC],lab[NC],stk[NC],ni_[NC],ns_[NC]; static unsigned char fresh[NC],solid[NC]; static F dT[NC],Tn[NC];
static F CM[NC],CX[NC*3],CV_[NC*3],CI[NC*6],CL_[NC*3],LO[NC*3],HI[NC*3]; static unsigned char anc[NC]; static int nlab;
// глыбы льда: клетки с одним номером, стоящие рядом, — одна глыба; только что застывшее сращивает соседей
static void blocks(int K){for(int i=0;i<K;i++){cid[i]=0;lab[i]=-1;fresh[i]=0;ni_[i]=ns_[i]=0;solid[i]=0;}int any=0;for(int p=0;p<np;p++)if(fz[p]&ICE){any=1;int e=cell(px+p*3);ni_[e]++;if(fz[p]&NEW||pT[p]<TF-.25f)fresh[e]=1;else cid[e]=id[p];} /* холодный лёд смерзается при касании, тающий — нет */nlab=0;if(!any)return;
 const int st[3]={1,SX,SX*SY};for(int s=0;s<K;s++){if(lab[s]>=0||!ni_[s])continue;int t=0,l=nlab++;anc[l]=0;stk[t++]=s;lab[s]=l;while(t){int e=stk[--t];for(int c=0;c<6;c++){int o=e+(c&1?-st[c>>1]:st[c>>1]);if(o<0||o>=K||lab[o]>=0||!ni_[o])continue;if(fresh[e]||fresh[o]||cid[o]==cid[e]){lab[o]=l;stk[t++]=o;}}}}
 for(int p=0;p<np;p++)if(fz[p]&ICE){int l=lab[cell(px+p*3)];id[p]=l+1;fz[p]&=~(NEW|FIX);if(fz[p]&ANC)anc[l]=1;}
 for(int p=0;p<np;p++)if(fz[p]&ICE&&anc[id[p]-1]){fz[p]|=FIX;ns_[cell(px+p*3)]++;for(int c=0;c<3;c++)pv[p*3+c]=0;for(int c=0;c<9;c++)pc[p*9+c]=0;}}
E int step(int ns,F dt,F GN,F flip,int iters){F iH=1/H,L[3]={NX*H,NY*H,NZ*H},ep=H*.02f,pm=H*H*H/r0;int open=PL[5]>0;
 // блоки масс и поле от них в узлах 6x6x6
 for(int i=0;i<BB*BB*BB*4;i++)bm[i]=0;for(int p=0;p<np;p+=4){F*x=px+p*3;int b=FL(x[0]*iH*.25f)+BB*(FL(x[1]*iH*.25f)+BB*FL(x[2]*iH*.25f));F m=pm*4;bm[b*4]+=m*x[0];bm[b*4+1]+=m*x[1];bm[b*4+2]+=m*x[2];bm[b*4+3]+=m;}
 for(int p=0;p<ns;p++){F*x=sx+p*3;int b=FL(cl(x[0]*iH*.25f,0,BB-1))+BB*(FL(cl(x[1]*iH*.25f,0,BB-1))+BB*FL(cl(x[2]*iH*.25f,0,BB-1)));F m=sm[p];bm[b*4]+=m*x[0];bm[b*4+1]+=m*x[1];bm[b*4+2]+=m*x[2];bm[b*4+3]+=m;}
 nblk=0;for(int b=0;b<BB*BB*BB;b++)if(bm[b*4+3]>0){F m=bm[b*4+3];bl[nblk][0]=bm[b*4]/m;bl[nblk][1]=bm[b*4+1]/m;bl[nblk][2]=bm[b*4+2]/m;bl[nblk++][3]=m;}
 for(int k=0;k<6;k++)for(int j=0;j<6;j++)for(int i=0;i<6;i++)pullb(i*L[0]/5,j*L[1]/5,k*L[2]/5,gn+3*(i+6*(j+6*k)),GN);
 #define GF(x,g) {F a_=cl(x[0]/L[0]*5,0,4.999f),b_=cl(x[1]/L[1]*5,0,4.999f),c_=cl(x[2]/L[2]*5,0,4.999f);int i_=FL(a_),j_=FL(b_),k_=FL(c_);a_-=i_;b_-=j_;c_-=k_;g[0]=g[1]=g[2]=0;for(int m_=0;m_<8;m_++){F w_=((m_&1)?a_:1-a_)*((m_>>1&1)?b_:1-b_)*((m_>>2)?c_:1-c_);F*n_=gn+3*(i_+(m_&1)+6*(j_+(m_>>1&1)+6*(k_+(m_>>2))));for(int e_=0;e_<3;e_++)g[e_]+=w_*n_[e_];}}
 for(int p=0;p<np;p++){if(fz[p]&FIX)continue;F*x=px+p*3,*v=pv+p*3;for(int c=0;c<3;c++)x[c]+=v[c]*dt;
  // не лезть внутрь твёрдого: выталкиваем туда, где его меньше
  F iX=x[0]*iH,iY=x[1]*iH,iZ=x[2]*iH;int i=FL(iX),j=FL(iY),k=FL(iZ);if(i>0&&j>0&&k>0&&i<NX-1&&j<NY-1&&k<NZ-1){int e=I(i,j,k);if(fc[e]>.62f&&!(fz[p]&ICE)){F g[3]={fc[e+1]-fc[e-1],fc[e+SX]-fc[e-SX],fc[e+SX*SY]-fc[e-SX*SY]},l=SQ(g[0]*g[0]+g[1]*g[1]+g[2]*g[2])+1e-4f;for(int c=0;c<3;c++)x[c]-=g[c]/l*H*.22f;}}
  if(PL[3]>0&&open){F n[3],d=pld(x[0],x[1],x[2],n);if(d<0){F u=v[0]*n[0]+v[1]*n[1]+v[2]*n[2];for(int c=0;c<3;c++){x[c]-=d*n[c];if(u<0)v[c]-=u*n[c];v[c]*=.985f;}}}
  if(open){int out=0;for(int c=0;c<3;c++)out|=x[c]<H||x[c]>L[c]-H;if(out){kill(p);p--;continue;}}
  F a=PL[0]-x[0],b=PL[1]-x[1],d=PL[2]-x[2],r=a*a+b*b+d*d,s=PL[4]/(r*SQ(r)),g[3];GF(x,g);v[0]+=(a*s+g[0])*dt;v[1]+=(b*s+g[1])*dt;v[2]+=(d*s+g[2])*dt;
  for(int c=0;c<3;c++){if(x[c]<ep){x[c]=ep;if(v[c]<0)v[c]=0;}if(x[c]>L[c]-ep){x[c]=L[c]-ep;if(v[c]>0)v[c]=0;}}}
 int K=I(0,0,NZ+1);for(int c=0;c<3;c++){for(int i=0;i<K;i++)S[c][i]=Sm[c][i]=Sv[c][i]=0;for(int i=0;i<K*2;i++)T2[c][i]=0;}for(int i=0;i<K;i++){rh[i]=0;ty[i]=0;fc[i]=0;gp[i]=0;hc[i]=ht[i]=0;}
 blocks(K);
 const F hx=NX-.0001f,hy=NY-.0001f,hz=NZ-.0001f;
 for(int p=0;p<np;p++){F*x=px+p*3,*v=pv+p*3;F X0=x[0]*iH,Y0=x[1]*iH,Z0=x[2]*iH;for(int c=0;c<3;c++){F a=c==0?mn(X0,hx):cl(X0-.5f,0,hx-1),b=c==1?mn(Y0,hy):cl(Y0-.5f,0,hy-1),d=c==2?mn(Z0,hz):cl(Z0-.5f,0,hz-1);int i=FL(a),j=FL(b),k=FL(d);a-=i;b-=j;d-=k;F*C=pc+p*9+c*3,b0=v[c]-H*(C[0]*a+C[1]*b+C[2]*d),cx=H*C[0],cy=H*C[1],cz=H*C[2];F*o=T2[c]+2*I(i,j,k);
   v128_t wx=wasm_f32x4_make(1-a,1-a,a,a),val=wasm_f32x4_make(b0,1,b0+cx,1),dy=wasm_f32x4_make(cy,0,cy,0),dz=wasm_f32x4_make(cz,0,cz,0);
   #define AD(O_,wt,V) wasm_v128_store(o+O_,wasm_f32x4_add(wasm_v128_load(o+O_),wasm_f32x4_mul(wasm_f32x4_mul(wx,wasm_f32x4_splat(wt)),V)))
   v128_t vy=wasm_f32x4_add(val,dy);AD(0,(1-b)*(1-d),val);AD(2*SX,b*(1-d),vy);AD(2*SX*SY,(1-b)*d,wasm_f32x4_add(val,dz));AD(2*SX*(SY+1),b*d,wasm_f32x4_add(vy,dz));}
  F w[8];int o=tri(3,x,w);for(int m=0;m<8;m++)rh[o+O[m]]+=w[m];int e=cell(x);ty[e]=1;hc[e]+=pm*CV;ht[e]+=pm*CV*pT[p];}
 for(int c=0;c<3;c++)for(int i=0;i<K;i++){F w=T2[c][i*2+1];W[c][i]=w;G[c][i]=w>1e-6f?T2[c][i*2]/w:0;}
 if(HAND[7]>0){F r=HAND[6];for(int c=0;c<3;c++)for(int k=0;k<=NZ;k++)for(int j=0;j<=NY;j++)for(int i=0;i<=NX;i++){int e=I(i,j,k);if(W[c][e]<=0)continue;F x=(i+(c==0?0:.5f))*H-HAND[0],y=(j+(c==1?0:.5f))*H-HAND[1],z=(k+(c==2?0:.5f))*H-HAND[2],d=x*x+y*y+z*z;if(d<r*r)G[c][e]+=(HAND[3+c]-G[c][e])*(1-d/(r*r))*.8f;}}
 // твёрдое, которого касается вода: его масса, объём и импульс ложатся в те же грани. sk: 0 твёрдое, 1 газ
 F iV=1/(H*H*H);for(int g=0;g<MS;g++)wet[g]=0;for(int p=0;p<ns;p++)if(sk[p]==0){F*x=sx+p*3;if(x[0]<0||x[1]<0||x[2]<0||x[0]>=L[0]||x[1]>=L[1]||x[2]>=L[2])continue;if(wetc(cell(x)))wet[sg[p]]=1;}
 for(int p=0;p<ns;p++){F*x=sx+p*3;if(x[0]<0||x[1]<0||x[2]<0||x[0]>=L[0]||x[1]>=L[1]||x[2]>=L[2])continue;int e=cell(x);if(sk[p]==1){gp[e]+=sh[p]/CV*iV;if(ty[e]==1){hc[e]+=sc[p];ht[e]+=sh[p];}continue;}F w[64];int id[64],nb=bx(3,x,id,w);for(int m=0;m<nb;m++)fc[id[m]]+=w[m]*1.03f*iV;
  int near=wetc(e);if(near){hc[e]+=sc[p];ht[e]+=sh[p];}
  if(!wet[sg[p]])continue;for(int c=0;c<3;c++){nb=bx(c,x,id,w);for(int m=0;m<nb;m++){S[c][id[m]]+=w[m]*1.03f*iV;Sm[c][id[m]]+=w[m]*sm[p]*iV;Sv[c][id[m]]+=w[m]*sm[p]*iV*sv[p*3+c];}}for(int m=bx(3,x,id,w)-1;m>=0;m--)if(ty[id[m]]!=1&&fc[id[m]]>.3f)ty[id[m]]=2;}
 for(int c=0;c<3;c++)for(int i=0;i<K;i++){B[c][i]=1;Gi[c][i]=G[c][i];Gu[c][i]=0;if(S[c][i]>1e-4f){F f=mn(1,S[c][i]),m=Sm[c][i]*f/S[c][i],mw=W[c][i]>1e-6f?mx(1-f,0):0,u=Sv[c][i]/Sm[c][i],M=m+mw;if(W[c][i]<=1e-6f)Gi[c][i]=u;Gu[c][i]=u;G[c][i]=(m*u+mw*G[c][i])/M;B[c][i]=1/mx(m+(1-f),.12f);W[c][i]=mx(W[c][i],f);S[c][i]=f;}}
 const int X=1,Y=SX,Z=SX*SY;
 if(nlab){static int cnt[NC];for(int i=0;i<K;i++)cnt[i]=0;for(int p=0;p<np;p++)cnt[cell(px+p*3)]++;for(int i=0;i<K;i++)solid[i]=ns_[i]>0&&ns_[i]*2>=cnt[i];const int st[3]={1,SX,SX*SY};
  for(int c=0;c<3;c++)for(int i=st[c];i<K;i++){int o=i-st[c];if(ni_[i]||ni_[o]){F f=(ni_[i]+ni_[o])/(F)(cnt[i]+cnt[o]);if(S[c][i]<=1e-4f)B[c][i]=1/(1-.083f*f);}if(solid[i]||solid[o]){B[c][i]=0;G[c][i]=0;}}}
 for(int k=0;k<=NZ;k++)for(int j=0;j<=NY;j++){int a=I(0,j,k),b=I(NX,j,k);G[0][a]=G[0][b]=B[0][a]=B[0][b]=0;}
 for(int k=0;k<=NZ;k++)for(int i=0;i<=NX;i++){int a=I(i,0,k),b=I(i,NY,k);G[1][a]=G[1][b]=B[1][a]=B[1][b]=0;}
 for(int j=0;j<=NY;j++)for(int i=0;i<=NX;i++){int a=I(i,j,0),b=I(i,j,NZ);G[2][a]=G[2][b]=B[2][a]=B[2][b]=0;}
 if(PL[3]>0&&open){F h=H*.5f,n[3];for(int k=0;k<=NZ;k++)for(int j=0;j<=NY;j++)for(int i=0;i<=NX;i++){int e=I(i,j,k);F x=i*H,y=j*H,z=k*H;if(pld(x+h,y+h,z+h,n)>2*H)continue;if(ty[e]==2&&pld(x+h,y+h,z+h,n)<-.5f*H)ty[e]=0;for(int c=0;c<3;c++){F d=pld(x+(c==0?0:h),y+(c==1?0:h),z+(c==2?0:h),n),f=cl(.5f+d*iH,0,1);B[c][e]*=f;if(f<=0)G[c][e]=0;}}}
 // давление горячего газа на поверхность воды: сглаженное, потому что молекул газа мало
 for(int r=0;r<2;r++){for(int k=1;k<NZ-1;k++)for(int j=1;j<NY-1;j++)for(int i=1;i<NX-1;i++){int e=I(i,j,k);gq[e]=(gp[e]*2+gp[e-X]+gp[e+X]+gp[e-Y]+gp[e+Y]+gp[e-Z]+gp[e+Z])*.125f;}for(int k=1;k<NZ-1;k++)for(int j=1;j<NY-1;j++)for(int i=1;i<NX-1;i++){int e=I(i,j,k);gp[e]=gq[e];}}
 {const int st[3]={1,SX,SX*SY};for(int c=0;c<3;c++)for(int k=(c==2);k<NZ;k++)for(int j=(c==1);j<NY;j++)for(int i=(c==0);i<NX;i++){int e=I(i,j,k),o=e-st[c];int a1=ty[e]==1&&!ty[o],a2=ty[o]==1&&!ty[e];if(!a1&&!a2)continue;F in=rh[a1?e:o]/r0-.5f,ou=rh[a1?o:e]/r0-.5f;F t=in<=.02f?.5f:ou>=0?1:in/(in-ou);B[c][e]/=cl(.5f+.5f*t,.35f,1);}}
 int nf=0;for(int s=0;s<2;s++)for(int k=0;k<NZ;k++)for(int j=0;j<NY;j++)for(int i=(j+k+s)&1;i<NX;i+=2){int e=I(i,j,k);if(ty[e]){fl[nf++]=e;F d=G[0][e+X]-G[0][e]+G[1][e+Y]-G[1][e]+G[2][e+Z]-G[2][e];
   if(ty[e]==1){F c=rh[e]/r0-mx(0,1-fc[e]);if(ni_[e]||(nlab&&((i&&ni_[e-X])||ni_[e+X]||(j&&ni_[e-Y])||ni_[e+Y]||(k&&ni_[e-Z])||ni_[e+Z])))d-=mx(-.1f,mn(c,.1f))*H/dt*.03f;else if(c>0&&fc[e]<.02f)d-=mn(c,.5f)*H/dt*.12f;else if(fc[e]<.05f&&(!i||ty[e-X]==1)&&(i==NX-1||ty[e+X]==1)&&(!j||ty[e-Y]==1)&&(j==NY-1||ty[e+Y]==1)&&(!k||ty[e-Z]==1)&&(k==NZ-1||ty[e+Z]==1))d-=mx(c,-.3f)*H/dt*.12f;}dv[e]=d;}else q[e]=mn(gp[e]*dt*iH,1.5f);}
 for(int it=0;it<iters;it++){F om=it<2?1.2f:1.82f;for(int a=0;a<nf;a++){int e=fl[a];F b0=B[0][e],b1=B[0][e+X],b2=B[1][e],b3=B[1][e+Y],b4=B[2][e],b5=B[2][e+Z],s=b0+b1+b2+b3+b4+b5;if(s<1e-5f){q[e]=0;continue;}F n=b0*(e>=X?q[e-X]:0)+b1*q[e+X]+b2*(e>=Y?q[e-Y]:0)+b3*q[e+Y]+b4*(e>=Z?q[e-Z]:0)+b5*q[e+Z];q[e]+=om*((n-dv[e])/s-q[e]);}}
 for(int k=0;k<NZ;k++)for(int j=0;j<NY;j++)for(int i=0;i<NX;i++){int e=I(i,j,k);if(i&&(ty[e]||ty[e-X]))G[0][e]-=B[0][e]*(q[e]-q[e-X]);if(j&&(ty[e]||ty[e-Y]))G[1][e]-=B[1][e]*(q[e]-q[e-Y]);if(k&&(ty[e]||ty[e-Z]))G[2][e]-=B[2][e]*(q[e]-q[e-Z]);}
 // стенки и тепло: всё, что в клетке с водой, тянется к общей температуре
 F al=1-1/(1+4.f*dt),wd=0;for(int k=0;k<NZ;k++)for(int j=0;j<NY;j++)for(int i=0;i<NX;i++){int e=I(i,j,k);if(hc[e]<=0)continue;F Tm=ht[e]/hc[e];if(!open&&(!i||!j||!k||i==NX-1||j==NY-1||k==NZ-1)){F w=(WT[0]-Tm)*hc[e]*mn(.5f,.5f*dt);ht[e]+=w;wd-=w;Tn[e]=ht[e]/hc[e];dT[e]=Tn[e]-Tm;}else{Tn[e]=Tm;dT[e]=0;}ht[e]=hc[e];hc[e]=Tm;}
 const F kc=mn(.6f*dt*iH*iH,.15f);for(int k=0;k<NZ;k++)for(int j=0;j<NY;j++)for(int i=0;i<NX;i++){int e=I(i,j,k);if(ht[e]<=0)continue;const int st[3]={1,SX,SX*SY},lim[3]={i,j,k},top[3]={NX-1,NY-1,NZ-1};for(int c=0;c<3;c++){int o=e+st[c];if(lim[c]==top[c]||ht[o]<=0)continue;F f=kc*mn(ht[e],ht[o])*(Tn[o]-Tn[e]);dT[e]+=f/ht[e];dT[o]-=f/ht[o];}}
 if(WT[1]>0)WT[0]+=wd/WT[1];
 for(int p=0;p<ns;p++){F*x=sx+p*3;for(int c=0;c<3;c++)dw[p*3+c]=dx[p*3+c]=0;if(x[0]<0||x[1]<0||x[2]<0||x[0]>=L[0]||x[1]>=L[1]||x[2]>=L[2])continue;int e=cell(x);F g[3];GF(x,g);
  if(sk[p]==1){if(ty[e]==1){sh[p]+=(hc[e]*sc[p]-sh[p])*al+dT[e]*sc[p];if(rh[e]>r0*.5f){int i=e%SX,j=e/SX%SY,k=e/(SX*SY);F n[3]={(i<NX-1?rh[e+X]:rh[e])-(i?rh[e-X]:rh[e]),(j<NY-1?rh[e+Y]:rh[e])-(j?rh[e-Y]:rh[e]),(k<NZ-1?rh[e+Z]:rh[e])-(k?rh[e-Z]:rh[e])},l=SQ(n[0]*n[0]+n[1]*n[1]+n[2]*n[2])+.3f,u=0;F uw[3];for(int c=0;c<3;c++){n[c]/=l;uw[c]=G[c][e];u+=(sv[p*3+c]-uw[c])*n[c];}(void)u;for(int c=0;c<3;c++)dw[p*3+c]=(uw[c]-n[c]*3.f-sv[p*3+c])*.5f; /* пузырь: вязкость гасит ход внутри воды, выталкивание ведёт наружу */}}continue;}
  int near=wetc(e);if(near)sh[p]+=(hc[e]*sc[p]-sh[p])*al+dT[e]*sc[p];
  if(!wet[sg[p]])continue;F w[64];int id[64];for(int c=0;c<3;c++){int nb=bx(c,x,id,w);F d=0,m=0;for(int a=0;a<nb;a++){int z=id[a];d+=w[a]*(G[c][z]-Gu[c][z]);}(void)m;dw[p*3+c]=d;}}
 for(int c=0;c<3;c++)for(int i=0;i<K;i++){T2[c][i*2]=G[c][i];T2[c][i*2+1]=G[c][i]-Gi[c][i];}
 F vm=0,sT=0,sV=0;int ne=0,nice=0;for(int l=0;l<nlab;l++){CM[l]=0;for(int c=0;c<3;c++){CX[l*3+c]=CV_[l*3+c]=CL_[l*3+c]=0;LO[l*3+c]=1e9f;HI[l*3+c]=-1e9f;}for(int c=0;c<6;c++)CI[l*6+c]=0;}
 for(int p=0;p<np;p++){F*x=px+p*3,*v=pv+p*3,old[3]={v[0],v[1],v[2]},g0[3],gd[3];F rel=0,X0=x[0]*iH,Y0=x[1]*iH,Z0=x[2]*iH;for(int c=0;c<3;c++){F a=c==0?mn(X0,hx):cl(X0-.5f,0,hx-1),b=c==1?mn(Y0,hy):cl(Y0-.5f,0,hy-1),d=c==2?mn(Z0,hz):cl(Z0-.5f,0,hz-1);int i=FL(a),j=FL(b),k=FL(d);a-=i;b-=j;d-=k;F*o=T2[c]+2*I(i,j,k);F*C=pc+p*9+c*3;
   v128_t n0=wasm_v128_load(o),n1=wasm_v128_load(o+2*SX),n2=wasm_v128_load(o+2*SX*SY),n3=wasm_v128_load(o+2*SX*(SY+1));v128_t B1=wasm_f32x4_splat(b),D1=wasm_f32x4_splat(d);
   v128_t l0=wasm_f32x4_add(n0,wasm_f32x4_mul(B1,wasm_f32x4_sub(n1,n0))),l1=wasm_f32x4_add(n2,wasm_f32x4_mul(B1,wasm_f32x4_sub(n3,n2))),m=wasm_f32x4_add(l0,wasm_f32x4_mul(D1,wasm_f32x4_sub(l1,l0)));
   v128_t gy0=wasm_f32x4_sub(n1,n0),gy=wasm_f32x4_add(gy0,wasm_f32x4_mul(D1,wasm_f32x4_sub(wasm_f32x4_sub(n3,n2),gy0))),gz=wasm_f32x4_sub(l1,l0);
   F m0=wasm_f32x4_extract_lane(m,0),m2=wasm_f32x4_extract_lane(m,2),d0=wasm_f32x4_extract_lane(m,1),d2=wasm_f32x4_extract_lane(m,3),y0=wasm_f32x4_extract_lane(gy,0),y2=wasm_f32x4_extract_lane(gy,2),z0=wasm_f32x4_extract_lane(gz,0),z2=wasm_f32x4_extract_lane(gz,2);
   F A0=m0+a*(m2-m0),di=d0+a*(d2-d0);C[0]=(m2-m0)*iH;C[1]=(y0+a*(y2-y0))*iH;C[2]=(z0+a*(z2-z0))*iH;rel+=(A0-old[c])*(A0-old[c]);g0[c]=A0;gd[c]=di;}
  if(fz[p]&FIX){for(int c=0;c<3;c++)v[c]=0;for(int c=0;c<9;c++)pc[p*9+c]=0;}
  else if(fz[p]&ICE){int l=id[p]-1;CM[l]+=1;for(int c=0;c<3;c++){v[c]=flip*(old[c]+gd[c])+(1-flip)*g0[c];CX[l*3+c]+=x[c];CV_[l*3+c]+=v[c];LO[l*3+c]=mn(LO[l*3+c],x[c]);HI[l*3+c]=mx(HI[l*3+c],x[c]);}}
  // внутреннее трение: слабое у волн, сильное у почти стоячей воды — иначе она не успокоится никогда
  else{F u2=PL[6]*H;for(int c=0;c<3;c++)v[c]=flip*(old[c]+gd[c])+(1-flip)*g0[c];F s_=v[0]*v[0]+v[1]*v[1]+v[2]*v[2],k_=1-dt*(VIS+STL*cl(1-s_/(u2*THR+1e-9f),0,1));for(int c=0;c<3;c++)v[c]*=k_;}
  F s2=v[0]*v[0]+v[1]*v[1]+v[2]*v[2];vm=mx(vm,s2);sV+=s2;if(s2>1600){F k=40/SQ(s2);v[0]*=k;v[1]*=k;v[2]*=k;}
  int e=cell(x);pT[p]+=(hc[e]-pT[p])*al+dT[e];
  {F y1=pm*CV,Lf=LFZ*pm;if(!(fz[p]&ICE)){if(pT[p]>TB){pl[p]+=(pT[p]-TB)*y1;pT[p]=TB;}else if(pl[p]>0){F y=mn(pl[p],(TB-pT[p])*y1);pl[p]-=y;pT[p]+=y/y1;}
    // вода у точки замерзания отдаёт теплоту плавления, и только отдав её всю, застывает
    else if(pT[p]<TF){pl[p]+=(pT[p]-TF)*y1;pT[p]=TF;if(pl[p]<=-Lf*(.75f+.5f*rnd())){pl[p]+=Lf;fz[p]=ICE|NEW;id[p]=0;int i=e%SX,j=e/SX%SY,k=e/(SX*SY);F n[3];if(open?PL[3]>0&&pld(x[0],x[1],x[2],n)<H:WT[0]<TF&&(!i||!j||!k||i==NX-1||j==NY-1||k==NZ-1))fz[p]|=ANC;}}
    else if(pl[p]<0){F y=mn(-pl[p],(pT[p]-TF)*y1);pl[p]+=y;pT[p]-=y/y1;}}
   else{nice++;if(pT[p]>TF){pl[p]+=(pT[p]-TF)*y1;pT[p]=TF;if(pl[p]>=Lf){pl[p]=0;fz[p]=0;id[p]=0;}}else if(pl[p]>0){F y=mn(pl[p],(TF-pT[p])*y1);pl[p]-=y;pT[p]+=y/y1;}else if(pl[p]<0){pT[p]+=pl[p]/y1;pl[p]=0;}}}sT+=pT[p];
  F u=PL[6]*H,sp=s2/(u+1e-6f),th=cl(1.1f-rh[e]/r0,0,1),jg=cl((SQ(rel/(u+1e-6f))-.5f)*.8f,0,1)*cl((sp-2.f)*.2f,0,1),rt=PL[7];if(fc[e]>.03f){jg=0;fo[p]*=.9f;}if(!(fz[p]&ICE))fo[p]=cl(fo[p]+(jg*(.06f+1.2f*th)*7.f-fo[p]*(.8f+4.f*(1-th)))*dt*rt,0,1);
  unsigned short*o=OUT+p*4;for(int c=0;c<3;c++)o[c]=(unsigned short)(cl(x[c]/L[c],0,1)*65535);{F uc=PL[6]*H,cm=cl(1.6f-SQ(s2)/(uc*.12f+1e-6f),0,1);o[3]=(unsigned short)(((int)(fo[p]*127)<<7)+(int)(cm*127)+(fz[p]&ICE?16384:0)+(rh[e]<r0*.35f?32768:0));}}
 // РОВНАЯ ГЛАДЬ. Сетка не видит бугорков мельче клетки и не выравнивает их. Спокойная вода должна лежать на одной высоте над планетой,
 // поэтому верхние кусочки медленной воды сползают к средней высоте соседей; волны быстрее порога это не трогает
 {F n0[3];pld(L[0]*.5f,L[1]*.5f,L[2]*.5f,n0);int ax=AB(n0[1])>.6f?1:AB(n0[0])>AB(n0[2])?0:2,b1=ax==0?1:0,b2=ax==2?1:2,N[3]={NX,NY,NZ},w=N[b1],d=N[b2];static F tp[SX*SX],av[SX*SX],t2[SX*SX],sl[SX*SX],cn_[SX*SX];
  if(PL[3]>0&&!open){for(int i=0;i<w*d;i++){tp[i]=-1e9f;sl[i]=cn_[i]=0;}
   #define COL(x) ((int)cl((x)[b1]*iH,0,w-1)+w*(int)cl((x)[b2]*iH,0,d-1))
   for(int p=0;p<np;p++)if(!(fz[p]&ICE)){F*x=px+p*3,n[3];if(rh[cell(x)]<r0*.3f)continue;F a=pld(x[0],x[1],x[2],n);int c=COL(x);if(a>tp[c])tp[c]=a;}
   for(int p=0;p<np;p++)if(!(fz[p]&ICE)){F*x=px+p*3,*v=pv+p*3,n[3];int c=COL(x);F a=pld(x[0],x[1],x[2],n);if(a>tp[c]-1.5f*H){sl[c]+=v[0]*v[0]+v[1]*v[1]+v[2]*v[2];cn_[c]+=1;}}
   for(int i=0;i<w*d;i++)av[i]=tp[i];
   for(int it=0;it<3;it++){for(int j=0;j<d;j++)for(int i=0;i<w;i++){int c=i+w*j;t2[c]=av[c];if(tp[c]<-1e8f)continue;F s=0,k=0;for(int b=-2;b<=2;b++)for(int a=-2;a<=2;a++){int i1=i+a,j1=j+b;if(i1<0||j1<0||i1>=w||j1>=d)continue;F q=av[i1+w*j1];if(q<-1e8f||AB(q-tp[c])>1.2f*H)continue;s+=q;k+=1;}t2[c]=k>0?s/k:av[c];}for(int i=0;i<w*d;i++)av[i]=t2[i];}
   F u2=PL[6]*PL[6]*H*H;for(int p=0;p<np;p++)if(!(fz[p]&ICE)){F*x=px+p*3,n[3];int c=COL(x);if(tp[c]<-1e8f||cn_[c]<1)continue;F a=pld(x[0],x[1],x[2],n),dep=tp[c]-a;if(dep>3*H||dep<0)continue;F calm=cl(1.5f-sl[c]/cn_[c]/(u2*.06f+1e-9f),0,1);if(calm<=0)continue;F g=cl(av[c]-tp[c],-.5f*H,.5f*H)*LVL*calm*(1-dep/(3*H));for(int k=0;k<3;k++)x[k]=cl(x[k]+n[k]*g,ep,L[k]-ep);}}}
 // ЛЁД: вся глыба летит и вертится как одно тело, скорости её кусочков складываются в общий ход и вращение
 for(int l=0;l<nlab;l++)if(CM[l]>0)for(int c=0;c<3;c++){CX[l*3+c]/=CM[l];CV_[l*3+c]/=CM[l];}
 if(nlab)for(int p=0;p<np;p++)if((fz[p]&(ICE|NEW|FIX))==ICE&&id[p]){int l=id[p]-1;F a=px[p*3]-CX[l*3],b=px[p*3+1]-CX[l*3+1],d=px[p*3+2]-CX[l*3+2],*v=pv+p*3,*J=CI+l*6,*Q=CL_+l*3;Q[0]+=b*v[2]-d*v[1];Q[1]+=d*v[0]-a*v[2];Q[2]+=a*v[1]-b*v[0];J[0]+=b*b+d*d;J[1]+=a*a+d*d;J[2]+=a*a+b*b;J[3]-=a*b;J[4]-=a*d;J[5]-=b*d;}
 for(int l=0;l<nlab;l++){F*J=CI+l*6,*Q=CL_+l*3,m=CM[l]*H*H*.05f;if(CM[l]<6){Q[0]=Q[1]=Q[2]=0;continue;}F a=J[0]+m,b=J[1]+m,d=J[2]+m,e=J[3],f=J[4],h=J[5],A_=b*d-h*h,B_=f*h-e*d,D_=e*h-b*f,q_=1/(a*A_+e*B_+f*D_),w0=(A_*Q[0]+B_*Q[1]+D_*Q[2])*q_,w1=(B_*Q[0]+(a*d-f*f)*Q[1]+(e*f-a*h)*Q[2])*q_,w2=(D_*Q[0]+(e*f-a*h)*Q[1]+(a*b-e*e)*Q[2])*q_;
  F s2=w0*w0+w1*w1+w2*w2,k=s2>4?2/SQ(s2):1,u2=PL[6]*H,vv=CV_[l*3]*CV_[l*3]+CV_[l*3+1]*CV_[l*3+1]+CV_[l*3+2]*CV_[l*3+2],g=1-dt*(VIS+STL*cl(1-vv/(u2*THR+1e-9f),0,1));Q[0]=w0*k*g;Q[1]=w1*k*g;Q[2]=w2*k*g;for(int c=0;c<3;c++)CV_[l*3+c]*=g;}
 // стенка не пускает глыбу целиком
 for(int l=0;l<nlab;l++)if(CM[l]>0&&!open)for(int c=0;c<3;c++){F a=LO[l*3+c]+CV_[l*3+c]*dt,b=HI[l*3+c]+CV_[l*3+c]*dt;if(a<ep)CV_[l*3+c]+=(ep-a)/dt;else if(b>L[c]-ep)CV_[l*3+c]-=(b-L[c]+ep)/dt;}
 if(nlab)for(int p=0;p<np;p++)if((fz[p]&(ICE|NEW|FIX))==ICE&&id[p]){int l=id[p]-1;F a=px[p*3]-CX[l*3],b=px[p*3+1]-CX[l*3+1],d=px[p*3+2]-CX[l*3+2],*v=pv+p*3,*w=CL_+l*3,r0_=w[1]*d-w[2]*b,r1=w[2]*a-w[0]*d,r2=w[0]*b-w[1]*a,h=dt*.5f;
   v[0]=CV_[l*3]+r0_+h*(w[1]*r2-w[2]*r1);v[1]=CV_[l*3+1]+r1+h*(w[2]*r0_-w[0]*r2);v[2]=CV_[l*3+2]+r2+h*(w[0]*r1-w[1]*r0_);F*C=pc+p*9;C[0]=C[4]=C[8]=0;C[1]=-w[2];C[2]=w[1];C[3]=w[2];C[5]=-w[0];C[6]=-w[1];C[7]=w[0];}
 if(WT[2]>0)TB=WT[2];
 // КИПЕНИЕ: кусочек не бывает горячее точки кипения, лишнее копится в нём скрытой теплотой (pl). Накопил блок 4x4x4 на частицу пара массой 1 — она выходит
 #define BK(x) (FL((x)[0]*iH*.25f)+BB*(FL((x)[1]*iH*.25f)+BB*FL((x)[2]*iH*.25f)))
 static F hb[BB*BB*BB];static int ls[MP];int need=(int)(1/pm+.5f);for(int b=0;b<BB*BB*BB;b++)hb[b]=0;int any=0;for(int p=0;p<np;p++)if(pl[p]>0&&!(fz[p]&ICE)){F*h=hb+BK(px+p*3);*h+=pl[p];any|=*h>=LAT;}
 if(any)for(int b=0;b<BB*BB*BB&&ne<48;b++)while(hb[b]>=LAT&&ne<48){int c=0;for(int p=0;p<np;p++)if(BK(px+p*3)==b&&!(fz[p]&ICE))ls[c++]=p;if(c<need)break;
   for(int a=0;a<need;a++){int m=a;for(int k=a+1;k<c;k++)if(pl[ls[k]]>pl[ls[m]])m=k;int t=ls[a];ls[a]=ls[m];ls[m]=t;}
   F R=LAT,h=0,v[3]={0,0,0},rest=0;for(int a=0;a<need;a++){int p=ls[a];R-=pl[p];h+=pT[p]*pm*CV;for(int d=0;d<3;d++)v[d]+=pv[p*3+d]/need;}for(int a=need;a<c;a++)rest+=pl[ls[a]];
   if(R>rest)break;if(R>0){F k=1-R/rest;for(int a=need;a<c;a++)pl[ls[a]]*=k;hb[b]=rest-R;}else{h-=R;hb[b]=rest;}
   F*o=EV+ne*8,*x=px+ls[0]*3;for(int d=0;d<3;d++){o[d]=x[d];o[3+d]=v[d];}o[6]=h;ne++;
   for(int a=1;a<need;a++){int t=ls[a],k=a;while(k&&ls[k-1]<t){ls[k]=ls[k-1];k--;}ls[k]=t;}for(int a=0;a<need;a++)kill(ls[a]);}
 ST[0]=SQ(vm);ST[3]=np?SQ(sV/np):0;ST[1]=np?sT/np:0;ST[2]=nf;ST[4]=nice;return ne;}
E void *memset(void*d,int c,unsigned long n){char*p=d;while(n--)*p++=c;return d;}
E void *memcpy(void*d,const void*s,unsigned long n){char*p=d;const char*q=s;while(n--)*p++=*q++;return d;}
