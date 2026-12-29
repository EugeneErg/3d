// Черновик «Испытания»: одно тело, один закон. Тетраэдры, явный счёт. Упругость neo-Hookean с пластическим течением (Simo, 1988), среднее давление в узлах (Bonet, Burton, 1998),
// излом по Griffith (1924): сжатие рвёт те же изъяны, что и растяжение, но при напряжении в 8 раз больше; полоса трещины (Bazant, Oh, 1983): работа на площадь не зависит от сетки.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <vector>
#include <string>
#include <numeric>
#include <algorithm>
#include <random>
#include <chrono>
using namespace std; typedef double D;
struct V{D x=0,y=0,z=0;}; V operator+(V a,V b){return{a.x+b.x,a.y+b.y,a.z+b.z};} V operator-(V a,V b){return{a.x-b.x,a.y-b.y,a.z-b.z};} V operator*(V a,D s){return{a.x*s,a.y*s,a.z*s};} D dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;} V cr(V a,V b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};} D len(V a){return sqrt(dot(a,a));}
struct M{D a[3][3]={};}; M mul(const M&A,const M&B){M C;for(int i=0;i<3;i++)for(int j=0;j<3;j++)C.a[i][j]=A.a[i][0]*B.a[0][j]+A.a[i][1]*B.a[1][j]+A.a[i][2]*B.a[2][j];return C;} M tr(const M&A){M C;for(int i=0;i<3;i++)for(int j=0;j<3;j++)C.a[i][j]=A.a[j][i];return C;}
D det(const M&A){auto&a=A.a;return a[0][0]*(a[1][1]*a[2][2]-a[1][2]*a[2][1])-a[0][1]*(a[1][0]*a[2][2]-a[1][2]*a[2][0])+a[0][2]*(a[1][0]*a[2][1]-a[1][1]*a[2][0]);}
M inv(const M&A){M C;auto&a=A.a;D d=1/det(A);for(int i=0;i<3;i++)for(int j=0;j<3;j++){int p=(j+1)%3,q=(j+2)%3,r=(i+1)%3,s=(i+2)%3;C.a[i][j]=(a[p][r]*a[q][s]-a[p][s]*a[q][r])*d;}return C;}
M cols(V a,V b,V c){M m;m.a[0][0]=a.x;m.a[1][0]=a.y;m.a[2][0]=a.z;m.a[0][1]=b.x;m.a[1][1]=b.y;m.a[2][1]=b.z;m.a[0][2]=c.x;m.a[1][2]=c.y;m.a[2][2]=c.z;return m;}
void eig(const M&S,D&e1,D&e3){D m=(S.a[0][0]+S.a[1][1]+S.a[2][2])/3;M B=S;for(int i=0;i<3;i++)B.a[i][i]-=m;D p=0;for(int i=0;i<3;i++)for(int j=0;j<3;j++)p+=B.a[i][j]*B.a[i][j];p=sqrt(p/6);if(p<1e-30){e1=e3=m;return;}D r=det(B)/(2*p*p*p);r=max(-1.,min(1.,r));D f=acos(r)/3;e1=m+2*p*cos(f);e3=m+2*p*cos(f+2*M_PI/3);}
V topdir(const M&S,D e,V old){M B=S;for(int i=0;i<3;i++)B.a[i][i]-=e;V a{B.a[0][0],B.a[1][0],B.a[2][0]},b{B.a[0][1],B.a[1][1],B.a[2][1]},c{B.a[0][2],B.a[1][2],B.a[2][2]};V p=cr(a,b),q=cr(b,c),z=cr(c,a);if(dot(q,q)>dot(p,p))p=q;if(dot(z,z)>dot(p,p))p=z;D l=len(p);return l>0?p*(1/l):old;}
// Вещество – числа: E, ν, плотность, предел текучести, упрочнение K·(e0+e)^n, вытяжка до разрыва, прочность на разрыв, работа трещины, разброс прочности (Weibull)
struct Mat{const char*n;D E,nu,rho,Y,K,h,duct,T,G,w;};
Mat mats[]={{"steel",2.05e11,.29,7850,2.5e8,7e8,.2,1.0,1.4e9,2e4,40},{"rubber",2e6,.49,1100,1e12,0,0,1e9,2.4e7,1e4,20},{"granite",4.76e10,.25,2650,1e12,0,0,1e9,1e7,60,20},{"glass",7.2e10,.23,2500,1e12,0,0,1e9,4.1e7,8,7},{"ice",9.1e9,.33,917,1e12,0,0,1e9,1e6,1.6,5},{"mortar",1.5e10,.2,2000,1e12,0,0,1e9,3e6,70,12}};
int main(int c,char**a){ string test=a[1]; Mat m; for(auto&q:mats)if(!strcmp(q.n,a[2]))m=q; D h=atof(a[3]),L[3]={atof(a[4]),atof(a[5]),atof(a[6])},speed=atof(a[7]),time=atof(a[8]); string out=a[9]; bool ball=test=="sphere";
 D mu=m.E/2/(1+m.nu),bulk=m.E/3/(1-2*m.nu); int n[3];for(int k=0;k<3;k++)n[k]=max(1,(int)lround(L[k]/h)); mt19937 r(5);uniform_real_distribution<D>u(0,1);
 vector<V>X; auto id=[&](int i,int j,int k){return(k*(n[1]+1)+j)*(n[0]+1)+i;}; for(int k=0;k<=n[2];k++)for(int j=0;j<=n[1];j++)for(int i=0;i<=n[0];i++){V p{i*L[0]/n[0]-L[0]/2,j*L[1]/n[1],k*L[2]/n[2]-L[2]/2};
  auto jit=[&](int q,int N){return q==0||q==N?0.:(u(r)-.5)*.35*h;}; p.x+=jit(i,n[0]);p.y+=jit(j,n[1]);p.z+=jit(k,n[2]);
  if(ball){V q{p.x,p.y-L[1]/2,p.z};D R=L[1]/2,l=len(q);if(fabs(l-R)<.18*h){q=q*(R/l);p={q.x,q.y+R,q.z};}} X.push_back(p);}
 for(auto&p:X)if(ball&&len(V{p.x,p.y-L[1]/2,p.z})>L[1]/2*1.0001)p=p; struct T4{int v[4];};vector<T4>t; for(int k=0;k<n[2];k++)for(int j=0;j<n[1];j++)for(int i=0;i<n[0];i++){int q[8];for(int b=0;b<8;b++)q[b]=id(i+(b&1),j+(b>>1&1),k+(b>>2)); static int A[5][4]={{0,1,2,4},{3,2,1,7},{5,4,7,1},{6,7,4,2},{1,2,4,7}},B[5][4]={{1,3,0,5},{2,0,3,6},{4,5,6,0},{7,6,5,3},{0,3,5,6}}; for(auto&s:((i+j+k)&1)?B:A)if(V z=(X[q[s[0]]]+X[q[s[1]]]+X[q[s[2]]]+X[q[s[3]]])*.25;!ball||len(V{z.x,z.y-L[1]/2,z.z})<L[1]/2)t.push_back({q[s[0]],q[s[1]],q[s[2]],q[s[3]]});}
 if(ball){vector<T4>o;for(auto&q:t){V A=X[q.v[1]]-X[q.v[0]],B=X[q.v[2]]-X[q.v[0]],C=X[q.v[3]]-X[q.v[0]];D vol=fabs(dot(A,cr(B,C))),ar=max(max(len(cr(A,B)),len(cr(B,C))),max(len(cr(A,C)),len(cr(B-A,C-A))));if(vol/ar>.3*h)o.push_back(q);}t=o;} int N=X.size(),Q=t.size(); vector<M>Bi(Q),Cp(Q);vector<D>W(Q),mass(N),d(Q),dc(Q),ep(Q),Te(Q),size(Q),nV(N); D dt=1e9,wave=sqrt((bulk+4*mu/3)/m.rho); weibull_distribution<D>wb(m.w,1);
 for(int e=0;e<Q;e++){auto&s=t[e].v;M A=cols(X[s[1]]-X[s[0]],X[s[2]]-X[s[0]],X[s[3]]-X[s[0]]);if(det(A)<0){swap(s[2],s[3]);A=cols(X[s[1]]-X[s[0]],X[s[2]]-X[s[0]],X[s[3]]-X[s[0]]);}W[e]=det(A)/6;Bi[e]=inv(A);for(int i=0;i<3;i++)Cp[e].a[i][i]=1;for(int k:s){mass[k]+=m.rho*W[e]/4;nV[k]+=W[e];}size[e]=cbrt(W[e]*6);
  D g=0;for(int i=0;i<3;i++)g=max(g,sqrt(Bi[e].a[i][0]*Bi[e].a[i][0]+Bi[e].a[i][1]*Bi[e].a[i][1]+Bi[e].a[i][2]*Bi[e].a[i][2]));dt=min(dt,.5/(g*wave)); Te[e]=m.T*pow(1e-4/W[e],1/m.w)*wb(r);}
 for(int k=0;k<N;k++)if(mass[k]==0){mass[k]=1e-9;X[k].y+=1;} vector<vector<int>>ne(N);for(int e=0;e<Q;e++)for(int k:t[e].v)ne[k].push_back(e); vector<vector<int>>nb(Q);for(int e=0;e<Q;e++){auto&s=t[e].v;for(int f:ne[s[0]])if(f!=e)nb[e].push_back(f);for(int k=1;k<4;k++)for(int f:ne[s[k]])if(f!=e)nb[e].push_back(f);sort(nb[e].begin(),nb[e].end());vector<int>o;for(size_t i=0;i<nb[e].size();){size_t j=i;while(j<nb[e].size()&&nb[e][j]==nb[e][i])j++;if(j-i>=3)o.push_back(nb[e][i]);i=j;}nb[e]=o;}
 vector<V>x=X,v(N),f(N),F4(Q*4);vector<D>Jn(N),Je(Q);vector<char>tip(Q);vector<V>nr(Q),mid(Q);for(int e=0;e<Q;e++){for(int k:t[e].v)mid[e]=mid[e]+X[k]*.25;} V bx{0,L[1]*.55,-L[2]/2-.1},bv{0,0,speed};D bm=33,R=.1; if(test=="sphere")for(auto&q:v)q.y=-speed;
 if(getenv("SAFE"))dt*=atof(getenv("SAFE"));int steps=time/dt;D force=0,peak=0,low=0;FILE*g=fopen((out+".csv").c_str(),"w");D acc=0;int cnt=0;D top=L[1],bot=0;fprintf(stderr,"%s dt %.3g мкс шагов %d\n",a[9],dt*1e6,steps);auto t0=chrono::steady_clock::now(); D damp=(test=="pull"||test=="squeeze")?.02*wave/L[1]:0;D cracked=0;
 for(int s=0;s<steps;s++){
  #pragma omp parallel for
  for(int e=0;e<Q;e++){auto&q=t[e].v;Je[e]=det(cols(x[q[1]]-x[q[0]],x[q[2]]-x[q[0]],x[q[3]]-x[q[0]]))/6;tip[e]=0;for(int o:nb[e])if(dc[o]>.99&&dot(nr[o],nr[o])>0&&fabs(dot(mid[e]-mid[o],nr[o]))<size[e]*.5){tip[e]=1;break;}}
  #pragma omp parallel for
  for(int k=0;k<N;k++){D w=0,o=0;for(int e:ne[k])if(dc[e]<.99){w+=Je[e];o+=W[e];}Jn[k]=o>0?w/o:1;}
  #pragma omp parallel for
  for(int e=0;e<Q;e++){auto&q=t[e].v;for(int k=0;k<4;k++)F4[e*4+k]=V();D J0=Je[e]/W[e];if(J0<.05||J0>30){d[e]=1;dc[e]=1;continue;}D J=d[e]>.99?J0:(Jn[q[0]]+Jn[q[1]]+Jn[q[2]]+Jn[q[3]])/4;if(J<.05)J=.05;
   M F=mul(cols(x[q[1]]-x[q[0]],x[q[2]]-x[q[0]],x[q[3]]-x[q[0]]),Bi[e]);D z=pow(J0,-2./3);M b=mul(mul(F,Cp[e]),tr(F));D tb=0;for(int i=0;i<3;i++){for(int j=0;j<3;j++)b.a[i][j]*=z;}tb=(b.a[0][0]+b.a[1][1]+b.a[2][2])/3;
   M S;D no=0;for(int i=0;i<3;i++)for(int j=0;j<3;j++){S.a[i][j]=mu*(b.a[i][j]-(i==j?tb:0));no+=S.a[i][j]*S.a[i][j];}no=sqrt(no);D p=bulk*(J-1)*J*.5*(1+1/J)/1; // давление Кирхгофа
   auto flow=[&](D lim){D k=lim/no;for(int i=0;i<3;i++)for(int j=0;j<3;j++){S.a[i][j]*=k;b.a[i][j]=S.a[i][j]/mu+(i==j?tb:0);}M Fi=inv(F);M C=mul(mul(Fi,b),tr(Fi));for(int i=0;i<3;i++)for(int j=0;j<3;j++)Cp[e].a[i][j]=C.a[i][j]/z;no=lim;};
   if(m.Y<1e11){D Y=max(m.Y,m.K*pow(ep[e]+pow(m.Y/m.K,1/m.h),m.h));D lim=sqrt(2./3)*Y;if(no>lim){ep[e]+=(no-lim)/(2*mu*tb)*sqrt(2./3);flow(lim);} if(ep[e]>m.duct&&p>0){dc[e]=min(1.,dc[e]+.02);if(dot(nr[e],nr[e])==0)nr[e]=V{0,1,0};}}
   M K=S;for(int i=0;i<3;i++)K.a[i][i]+=p;for(int i=0;i<3;i++)for(int j=0;j<3;j++)K.a[i][j]/=J;D e1,e3;eig(K,e1,e3);
   // Griffith: рвёт либо растяжение, либо сжатие восьмикратное. Рядом с трещиной сетка не видит остроты кончика, там решает работа трещины.
   D Tn=Te[e];if(tip[e]&&e1>0){D psi=mu/2*max(0.,3*tb-3)+bulk/2*(J-1)*(J-1);if(psi>0)Tn=min(Tn,e1*sqrt(m.G/size[e]/psi));}D over=3*e1+e3>0?e1/Tn:(e1-e3)*(e1-e3)/(-8*Tn*(e1+e3)+1e-9);
   if(over>1&&dc[e]<1){ if(3*e1+e3>0&&dot(nr[e],nr[e])==0){V q=topdir(K,e1,V{0,1,0});M Ft=tr(F);V w{Ft.a[0][0]*q.x+Ft.a[0][1]*q.y+Ft.a[0][2]*q.z,Ft.a[1][0]*q.x+Ft.a[1][1]*q.y+Ft.a[1][2]*q.z,Ft.a[2][0]*q.x+Ft.a[2][1]*q.y+Ft.a[2][2]*q.z};nr[e]=w*(1/len(w));}D band=2*m.G/Tn/size[e],el=Tn/m.E;D k=1-1/over; // сколько лишней деформации ушло в раскрытие
     dc[e]=min(1.,dc[e]+(band>el?max(.0,k)*el/(band)*.5:1.));}
   D keep=1-dc[e];d[e]=dc[e]; if(dc[e]>0){ // трещиноватое: растяжения не держит, сжатое трётся
     if(p>0)p*=keep; D lim=no*keep+(p<0?min(no*(1-keep),.7*-p):0.); if(dc[e]>.99&&no>lim&&no>0)flow(max(lim,1e-3)); else if(no>0){for(int i=0;i<3;i++)for(int j=0;j<3;j++)S.a[i][j]*=lim/no;}}
   for(int i=0;i<3;i++)S.a[i][i]+=p;M P=mul(S,tr(inv(F)));M H=mul(P,tr(Bi[e]));V s1{H.a[0][0],H.a[1][0],H.a[2][0]},s2{H.a[0][1],H.a[1][1],H.a[2][1]},s3{H.a[0][2],H.a[1][2],H.a[2][2]};F4[e*4+1]=s1*-W[e];F4[e*4+2]=s2*-W[e];F4[e*4+3]=s3*-W[e];F4[e*4]=(s1+s2+s3)*W[e];}
  #pragma omp parallel for
  for(int k=0;k<N;k++){V s;for(int e:ne[k])for(int i=0;i<4;i++)if(t[e].v[i]==k)s=s+F4[e*4+i];f[k]=s;}
  D now=s*dt,ramp=min(1.,now/(time*.1)),push=0;V kick;
  if(test=="pull"||test=="squeeze")top+=(test=="pull"?1:-1)*speed*ramp*dt; bx=bx+bv*dt;
  for(int k=0;k<N;k++){V w=v[k]+f[k]*(dt/mass[k]);w=w*(1-damp*dt);V y=x[k]+w*dt;
   if(test=="pull"){int j=k/(n[0]+1)%(n[1]+1);if(j==0||j==n[1]){if(j)push-=f[k].y;w=V{0,j?speed*ramp:0,0};y=x[k]+w*dt;}}
   if(test=="squeeze"){for(int side=0;side<2;side++){D wall=side?top:0,vw=side?-speed*ramp:0;if(side?y.y>wall:y.y<wall){D old=w.y;w.y=(wall-x[k].y)/dt;D j=fabs(old-w.y);if(side)push+=mass[k]*(old-w.y)/dt;D sl=hypot(w.x,w.z),fr=min(sl,.3*j);if(sl>0){w.x*=1-fr/sl;w.z*=1-fr/sl;}y=x[k]+w*dt;}}}
   if(test=="sphere"&&y.y<0){D j=fabs(w.y+x[k].y/dt);push+=mass[k]*j/dt;w.y=-x[k].y/dt;D sl=hypot(w.x,w.z),fr=min(sl,.5*j);if(sl>0){w.x*=1-fr/sl;w.z*=1-fr/sl;}y=x[k]+w*dt;}
   if(test=="hit"){V q=y-bx;D l=len(q);if(l<R&&l>0){V dn=q*(1/l);D j=(R-l)/dt;w=w+dn*j;kick=kick+dn*(mass[k]*j);push+=mass[k]*j/dt;y=x[k]+w*dt;}}
   v[k]=w;x[k]=y;}
  bv=bv-kick*(1/bm); acc+=push;cnt++;peak=max(peak,push);int every=max(1,steps/200);if(cnt==every){ if(getenv("LOG")){int nd=0;D vm=0,ek=0;for(int e=0;e<Q;e++)nd+=dc[e]>.99;for(int k=0;k<N;k++){vm=max(vm,len(v[k]));ek+=mass[k]*dot(v[k],v[k])/2;}printf("%.6f %g МПа разбито %d vmax %.2f Ek %.4f\n",now,acc/cnt/(L[0]*L[2])/1e6,nd,vm,ek);}fprintf(g,"%g %g %g\n",now,(top-L[1])/L[1],acc/cnt/(L[0]*L[2]));acc=cnt=0;}
 }
 fclose(g);vector<int>P(Q);iota(P.begin(),P.end(),0);auto root=[&](int i){while(P[i]!=i)i=P[i]=P[P[i]];return i;};for(int e=0;e<Q;e++)if(dc[e]<.99)for(int o:nb[e])if(dc[o]<.99)P[root(o)]=root(e);
 vector<D>sz(Q);D all=0,dust=0;for(int e=0;e<Q;e++){all+=W[e];if(dc[e]<.99)sz[root(e)]+=W[e];else dust+=W[e];}vector<D>o=sz;sort(o.rbegin(),o.rend());int many=0;for(D q:o)many+=q>all*.002;
 printf("%s %s: частей %d, шагов %d, %.0f с; кусков %d, крупнейшие %%:",a[1],a[2],Q,steps,chrono::duration<D>(chrono::steady_clock::now()-t0).count(),many);for(int i=0;i<6&&o[i]>all*.002;i++)printf(" %.0f",100*o[i]/all);printf("; раздроблено %.0f %%; сила до %.3f МН",100*dust/all,peak/1e6);if(test=="hit")printf("; шар после %.1f м/с",bv.z);puts("");
 g=fopen((out+".off").c_str(),"w");fprintf(g,"%d %d\n",N,Q);for(auto&p:x)fprintf(g,"%g %g %g\n",p.x,p.y,p.z);for(int e=0;e<Q;e++)fprintf(g,"%d %d %d %d %d %g %g\n",t[e].v[0],t[e].v[1],t[e].v[2],t[e].v[3],dc[e]>.99?-1:sz[root(e)]>all*.002?root(e):-1,dc[e],ep[e]);fclose(g);
}
