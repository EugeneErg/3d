/** Shared: how a point of the world lands on the screen, and how far a depth value is. */
const camera = `
uniform vec3 eye,right,up,forward;uniform vec2 spread;uniform float parallel,plain;uniform vec4 cut;
// Nothing behind the plane of a mirror is seen in it.
bool hidden(vec3 p){return dot(cut,vec4(p,1.))<0.;}
const float NEAR=.05,FAR=40.;const float PA=(FAR+NEAR)/(FAR-NEAR),PB=-2.*FAR*NEAR/(FAR-NEAR);
vec4 project(vec3 p){vec3 d=p-eye;float z=dot(d,forward);vec2 q=vec2(dot(d,right),dot(d,up))/spread;
return parallel>.5?vec4(q,z/6.-1.,1.):vec4(q,PA*z+PB,z);}
float depthOf(float z){return parallel>.5?z/12.:(PA+PB/z)*.5+.5;}
float distanceOf(float depth){return PB/(depth*2.-1.-PA);}`;

const light = `
uniform sampler2D shadow;uniform vec3 sun,sunRight,sunUp,sunEye;uniform float sunSpread;
uniform float dark,lamp;uniform vec3 sunForward;
// Light comes from the sun, equal everywhere, or from a small lamp: to every place its own way and weaker with the square of distance.
vec3 toward(vec3 p){return lamp>.5?normalize(sunEye-p):sun;}
float power_(vec3 p){vec3 d=sunEye-p;return lamp>.5?1.9/dot(d,d):1.;}
float star(vec3 d){vec3 g=floor(d*90.);float h=fract(sin(dot(g,vec3(127.1,311.7,74.7)))*43758.5);vec3 c=fract(d*90.)-.5;return h>.988?smoothstep(.2,.0,length(c))*fract(h*977.):0.;}
vec3 sky(vec3 d){if(dark>.5)return vec3(.004,.005,.009)+star(d)+vec3(1.,.95,.85)*pow(max(dot(d,sun),0.),2500.)*8.;float h=max(d.y,0.);if(lamp>.5)return mix(vec3(.050,.054,.064),vec3(.016,.018,.026),h);vec3 c=mix(vec3(.84,.89,.93),vec3(.36,.55,.76),pow(h,.55));return c+vec3(1.,.93,.8)*pow(max(dot(d,sun),0.),350.)*2.;}
float lit(vec3 p){vec3 d=p-sunEye;float far=dot(d,sunForward);if(far<.06)return 1.;vec2 q=vec2(dot(d,sunRight),dot(d,sunUp))/sunSpread/(lamp>.5?far:1.)*.5+.5;float z=lamp>.5?(PA+PB/(far-.012))*.5+.5+.0012:far/12.,s=0.;vec2 t=1./vec2(textureSize(shadow,0));
if(any(lessThan(q,vec2(0)))||any(greaterThan(q,vec2(1))))return 1.;
for(int i=0;i<9;i++)s+=texture(shadow,q+vec2(i%3-1,i/3-1)*t).x<z-.0012?0.:1.;return s/9.;}
float hash(vec3 p){p=fract(p*vec3(.1031,.1030,.0973));p+=dot(p,p.yxz+33.33);return fract((p.x+p.y)*p.z);}
float noise(vec3 p){vec3 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);
return mix(mix(mix(hash(i),hash(i+vec3(1,0,0)),f.x),mix(hash(i+vec3(0,1,0)),hash(i+vec3(1,1,0)),f.x),f.y),
mix(mix(hash(i+vec3(0,0,1)),hash(i+vec3(1,0,1)),f.x),mix(hash(i+vec3(0,1,1)),hash(i+vec3(1,1,1)),f.x),f.y),f.z);}
// How much of the sky a point sees. The map made from the sun is a relief of the scene, so rays towards the sky are followed over it.
uniform sampler2D above,below;uniform vec4 plan;uniform float space;
float open_(vec3 p,vec3 n){if(space>.5)return 0.;float seen=0.,all=0.;for(int i=0;i<10;i++){float a=float(i)*2.39996+.4,u=.25+.7*fract(float(i)*.618),r=sqrt(1.-u*u);vec3 d=vec3(cos(a)*r,u,sin(a)*r);float w=max(dot(d,n),0.);if(w<=0.)continue;all+=w;float free=1.;
for(int k=0;k<4;k++){float far=(k==0?.025:k==1?.07:k==2?.15:.32)*(.75+.5*fract(float(i)*.37));vec3 q=p+n*.007+d*far;vec2 m=(q.xz-plan.xy)/plan.z*.5+.5;if(any(lessThan(m,vec2(0)))||any(greaterThan(m,vec2(1))))break;
float top=plan.w-texture(above,m).x*12.,low=texture(below,vec2(m.x,1.-m.y)).x*12.-plan.w;free=min(free,1.-smoothstep(-.002,.012,min(top-q.y,q.y-low)));}seen+=w*free;}return all>0.?seen/all:0.;}
// The floor fills most of the picture, so what it sees of the sky is found once for a whole frame.
uniform sampler2D floorSky;float floorSees(vec3 p){vec2 m=(p.xz-plan.xy)/plan.z*.5+.5;return space>.5?0.:any(lessThan(m,vec2(0)))||any(greaterThan(m,vec2(1)))?1.:texture(floorSky,m).x;}
// Two sources of light and nothing else: the sun, and the sky as far as it is seen. The third term is their light thrown back by the ground.
// Under something that hangs above there is no sky, but the lit ground reaches its underside and comes back down: the same share as an underside gets.
// Flames light things around them; in sunlight that is hardly seen, as in life.
uniform vec4 flame;vec3 byFire(vec3 p,vec3 n){vec3 d=flame.xyz-p;float r2=dot(d,d)+.012;return vec3(1.,.52,.20)*max(dot(n,d)/sqrt(r2)*.75+.25,0.)*flame.w/r2;}
vec3 daylight(vec3 p,vec3 n,float s){if(lamp>.5)return byFire(p,n)+vec3(.085,.075,.062)*(.55+.45*n.y)+vec3(1.,.86,.66)*max(dot(n,toward(p)),0.)*s*power_(p);float up=n.y*.5+.5,sees=p.y<.006&&n.y>.999?floorSees(p):open_(p,n);vec3 fromSky=vec3(.34,.42,.54)*up*sees,fromGround=vec3(.26,.25,.23)*((1.-up)*mix(.3,1.,sees)+up*(1.-sees)*.3)*(1.-space);return byFire(p,n)+fromSky+fromGround+vec3(.86,.82,.74)*max(dot(n,sun),0.)*s;}
vec3 shine(vec3 base,vec3 n,vec3 ray,vec3 p,float gloss,float power){float s=lit(p+n*.004);vec3 h=normalize(toward(p)-ray);return base*daylight(p,n,s)+vec3(1.,.96,.9)*pow(max(dot(n,h),0.),power)*gloss*s*power_(p);}`;

/** look: 0 rock, 2 metal, 3 sand, 4 wood; clear matter has a pass of its own */
const matter = `
uniform float crystalSize,shares[4];uniform vec3 minerals[4];
float damp=0.;  // of loose matter: water between grains darkens it
vec4 crystal(vec3 p){vec3 i=floor(p),f=p-i,own=vec3(0);float near=9.;for(int z=-1;z<=1;z++)for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){vec3 c=vec3(x,y,z),g=i+c;vec3 d=c+vec3(hash(g+.1),hash(g+17.3),hash(g+41.7))-f;float l=dot(d,d);if(l<near){near=l;own=g;}}return vec4(hash(own+7.7),hash(own+91.1),0,0);}
vec3 surface(int look,vec3 base,vec3 rest,inout vec3 n,vec3 ray,vec3 p,bool fresh){
if(look==2){float brushed=noise(rest*vec3(260.,18.,260.))*.06;vec3 r=reflect(ray,n);vec3 env=r.y>0.||dark>.5?sky(r):vec3(.42,.41,.40);return mix(shine(base+brushed,n,ray,p,.7,60.),env*base*1.5,.45);}
if(look==3){float near=1.-smoothstep(1.,4.5,length(p-eye));vec3 g=floor(rest*700.);float pick=hash(g),tone=noise(rest*170.)*.5+noise(rest*420.)*.5;n=normalize(n+(vec3(noise(rest*500.),noise(rest*500.+31.),noise(rest*500.+57.))-.5)*(.25+.55*near));
vec3 c=base*(.80+.30*tone);c=mix(c,vec3(.93,.88,.78),step(.86,pick)*.55*near);c=mix(c,vec3(.42,.30,.20),step(pick,.10)*.55*near);return shine(c*(1.-.45*damp),n,ray,p,.03+.35*damp*damp,14.+60.*damp);}
if(look==1){float vein=noise(rest*300.);return shine(vec3(.80,.88,.93)*(.86+.2*vein),n,ray,p,.18,60.)+sky(reflect(ray,n))*.10;}
if(look==6){float speck=noise(rest*900.)*.5+noise(rest*260.)*.5;float rim=pow(1.-max(dot(-ray,n),0.),3.);return shine(base*(.86+.22*speck),n,ray,p,.05,14.)+sky(reflect(ray,n))*rim*.10*open_(p,n);}
if(look==8)return shine(base,n,ray,p,.5,60.)+sky(reflect(ray,n))*(.04+.5*pow(1.-max(dot(-ray,n),0.),5.));
if(look==5){float turn=sin(rest.x*420.+rest.y*3.)*.5+.5;return shine(base*(.55+.5*turn),n,ray,p,.03,10.);}
if(look==9){float crack=smoothstep(.42,.5,noise(rest*vec3(90.,130.,130.)))*.6+.4;return shine(base*(.6+.5*noise(rest*420.))*crack,n,ray,p,.10,18.);}
if(look==4){float ring=noise(vec3(rest.x*3.,rest.y*60.,rest.z*60.)),fine=noise(vec3(rest.x*14.,rest.y*240.,rest.z*240.));return shine(base*(.72+.35*ring+.12*fine),n,ray,p,.06,20.);}
vec4 cell=crystal(rest/crystalSize);float pick=cell.x,sum=0.;vec3 grain=base;for(int i=0;i<4;i++){sum+=shares[i];if(pick<=sum){grain=minerals[i];break;}}
grain*=.90+.2*cell.y;float away=length(p-eye);float blur=smoothstep(1.2,4.,away);grain=mix(grain,base,blur*.45);
float e=fresh?.42:.13,s=fresh?70.:150.;vec3 bump=vec3(noise(rest*s),noise(rest*s+31.),noise(rest*s+57.))-.5;n=normalize(n+bump*e);
return shine(grain*(fresh?1.12:.96),n,ray,p,.05,12.);}`;

/** Rays for mirrors: each is followed from body to body, from mirror to mirror, until it meets something that is not one. */
const mirrors = `
// Light that hot matter gives off by itself: Planck's law for red, green and blue.
// Measured against a white sheet in full sun (about 1600, 1800 and 2000 W/m2 per micron), and brought to the scale of the screen.
// A lamp lights hundreds of times weaker, the eye opens, and the same iron seems far brighter.
vec3 glow(float t){return t<750.?vec3(0):min(vec3(1.7),pow(vec3(2.75e6,3.97e6,8.2e6)*exp(-14388./(vec3(.61,.555,.465)*t))*(lamp>.5?200.:1.),vec3(.4545)));}
// Water that lies on a body: k is its warmth in whole kelvins, and the fraction is how much water there is. Fine droplets whiten
// the skin, grown ones are seen one by one and darken what is under them; below freezing it is hoarfrost.
precision highp sampler3D;uniform sampler3D warmths;uniform sampler2D warmBoxes;
// Below nothing k is the number of a block of cells: the warmth of a body differs from place to place.
float warmth_(float k,vec3 rest){if(k>=0.)return k;int s=int(-k-.5);vec3 u=clamp((rest-texelFetch(warmBoxes,ivec2(0,s),0).xyz)/texelFetch(warmBoxes,ivec2(1,s),0).xyz,.0625,.9375);
vec2 v=texture(warmths,vec3(u.xy,(u.z+float(s))/48.)).rg;return floor(v.x+(noise(rest*420.)-.5)*3.)+clamp(v.y,0.,1.)*.95;}
vec3 dewy(vec3 c,vec3 n,vec3 ray,vec3 rest,vec3 p,float k){float q=fract(k)/.95;if(q<.02)return c;vec3 day=daylight(p,n,lit(p+n*.004));
if(k<272.){float f=noise(rest*700.)*.5+noise(rest*190.)*.5,cover=smoothstep(0.,.2,q*(.55+.9*f));vec3 m=normalize(n+(vec3(noise(rest*900.),noise(rest*900.+31.),noise(rest*900.+57.))-.5)*.5);return mix(c,vec3(.90,.94,.98)*daylight(p,m,lit(p+n*.004))*(.85+.25*f),cover*.88);}
float kg=q*q*.1,white=1.-exp(-kg/.0012),grown=smoothstep(.012,.05,kg);c=mix(c,vec3(.85,.90,.94)*day,white*.34*(1.-grown*.9));
vec3 g=rest/.0032,at=floor(g);float px=length(fwidth(rest))/.0032,fade=clamp(1.5-px*2.2,0.,1.);if(fade<=0.)return mix(c,c*.82,grown);
vec3 o=vec3(hash(at),hash(at+7.3),hash(at+13.7)),d=fract(g)-.5-(o-.5)*.4;float r=.22+.24*q*o.x,l=length(d);float bead=(1.-smoothstep(r-px,r+px,l))*grown*fade;
vec3 m=normalize(n+(d-n*dot(d,n))/r*.8);vec3 h=normalize(toward(p)-ray);return mix(mix(c,c*.86,grown),c*.72+sky(reflect(ray,m))*.16+vec3(1.,.97,.92)*pow(max(dot(m,h),0.),90.)*1.2*lit(p+n*.004),bead);}
uniform sampler2D solids;uniform int solidCount,bounces;uniform vec3 colors[16];uniform int looks[16];uniform vec3 vessel;
vec4 cell_(int row,int k){return texelFetch(solids,ivec2(k,row),0);}
vec3 unturn(vec4 q,vec3 v){vec3 u=-q.yzw;return v+2.*cross(u,cross(u,v)+q.x*v);}
float meet(vec3 o,vec3 d,out vec3 n,out int which){float best=1e9;which=-1;for(int i=0;i<solidCount;i++){vec4 c=cell_(i,0);vec3 m=o-c.xyz;float b=dot(m,d),h=b*b-dot(m,m)+c.w*c.w;if(h<=0.||-b+sqrt(h)<0.||-b-sqrt(h)>best)continue;
int planes=int(cell_(i,3).w+.5);if(looks[int(cell_(i,2).w+.1)]==1)continue;if(planes==0){float t=-b-sqrt(h);if(t>1e-4&&t<best){best=t;which=i;n=normalize(m+d*t);}continue;}
float in_=-1e9,out_=1e9;vec3 face=vec3(0);for(int k=0;k<planes;k++){vec4 w=cell_(i,4+k);float gap=dot(w.xyz,o)-w.w,pace=dot(w.xyz,d);if(abs(pace)<1e-7){if(gap>0.){out_=-1e9;break;}continue;}float t=-gap/pace;if(pace<0.){if(t>in_){in_=t;face=w.xyz;}}else out_=min(out_,t);if(in_>out_)break;}
if(in_<=out_&&in_>1e-4&&in_<best){best=in_;which=i;n=face;}}return best;}
vec3 thrown(vec3 p,vec3 r){vec3 tint=vec3(1);for(int bounce=0;bounce<bounces;bounce++){vec3 n;int i;float t=meet(p,r,n,i),floor_=r.y<0.?-p.y/r.y:1e9;
if(i<0||floor_<t){if(floor_>1e8)return tint*sky(r);vec3 g=p+r*floor_;bool inside=all(greaterThan(g.xz,vec2(0)))&&all(lessThan(g.xz,vessel.xz));vec2 q=abs(fract(g.xz/.2+.5)-.5)*.2;float line=1.-smoothstep(.0006,.0026,min(q.x,q.y));vec3 f=(inside?vec3(.74,.74,.72):vec3(.60,.61,.61))*(1.-.12*line);return tint*mix(f*daylight(g,vec3(0,1,0),lit(g)),sky(vec3(r.x,.02,r.z)),1.-exp(-max(floor_-3.,0.)*.12));}
p+=r*t;vec4 turn=cell_(i,1),body=cell_(i,2),shift=cell_(i,3);int s=int(body.w+.1);vec3 rest=unturn(turn,p-body.xyz)+shift.xyz,rn=unturn(turn,n);
if(looks[s]==7&&(shift.w<.5||abs(dot(rest,rn))<.02)){tint*=vec3(.93,.955,.94);r=reflect(r,n);p+=n*1e-4;continue;}
if(looks[s]==7)return tint*shine(vec3(.30,.50,.44),n,r,p,.6,60.);return tint*surface(looks[s],colors[s],rest,n,r,p,false);}return tint*sky(r)*.7;}
vec3 mirror(vec3 n,vec3 ray,vec3 p,vec3 rest,bool round_){vec3 m=round_?vec3(0):normalize(cross(dFdx(rest),dFdy(rest)));if(!round_&&abs(dot(rest,m))>=.02)return shine(vec3(.30,.50,.44),n,ray,p,.6,60.);
return thrown(p+n*1e-4,reflect(ray,n))*vec3(.93,.955,.94);}`;

export const solidVertex = `${camera}
layout(location=0) in vec3 at;layout(location=1) in vec3 normal;layout(location=2) in vec3 rest;layout(location=3) in float look;layout(location=4) in float heat;
layout(location=5) in float which;uniform sampler2D poses;  // lumps of ice are drawn all at once: each corner knows its lump
uniform int looks[16],clear;uniform vec3 place;uniform vec4 turn;out vec3 P,N,R;flat out float L,K;
vec3 spin(vec4 q,vec3 v){return v+2.*cross(q.yzw,cross(q.yzw,v)+q.x*v);}
void main(){vec4 seat=vec4(place,look),q=turn;if(which>-.5){seat=texelFetch(poses,ivec2(0,int(which+.1)),0);q=texelFetch(poses,ivec2(1,int(which+.1)),0);}
if(which<-1.5){gl_Position=vec4(2,2,2,1);return;}P=seat.xyz+spin(q,at);K=heat;N=spin(q,normal);R=rest;L=seat.w;gl_Position=(looks[int(L+.1)]==1)==(clear==1)?project(P):vec4(2,2,2,1);}`;
export const solidFragment = `${camera}${light}${matter}${mirrors}
in vec3 P,N,R;flat in float L,K;out vec4 color;uniform int traced;
void main(){if(hidden(P))discard;float K_=warmth_(K,R);int s=int(L+.1);if(traced==0&&looks[s]==7){color=vec4(sky(reflect(normalize(P-eye),normalize(N)))*.93,1);return;}damp=clamp(length(N)-1.,0.,1.);vec3 n=normalize(N);if(looks[s]==7){color=vec4(mirror(n,normalize(P-eye),P,R,false),1);return;}float coal=looks[s]==4||looks[s]==9?clamp((fract(L+.1)-.1)/.85,0.,1.):0.;color=vec4(dewy(surface(looks[s],mix(colors[s],looks[s]==9?vec3(.62,.60,.57):vec3(.035,.032,.030),coal),R,n,normalize(P-eye),P,fract(L+.1)>.4),n,normalize(P-eye),R,P,K_)*(1.-.75*smoothstep(900.,1300.,K_))+glow(K_),1);}`;

/** Clear matter lets part of the sunlight through, so its shadow is thin. */
export const clearShadowFragment = `in vec3 P,N,R;flat in float L;void main(){ivec2 q=ivec2(gl_FragCoord.xy);if((q.x+q.y)%3!=0)discard;}`;

/** The near side of clear matter: only its distance, to be smoothed where the matter was melting. */
export const clearFrontFragment = `${camera}
in vec3 P,N,R;flat in float L;out float z;void main(){if(hidden(P))discard;z=dot(P-eye,forward);}`;

/** The far side of clear matter: its normal and distance. */
export const clearBackFragment = `${camera}
in vec3 P,N,R;flat in float L;out vec4 far;void main(){if(hidden(P))discard;far=vec4(normalize(N),dot(P-eye,forward));}`;

/** Light bends on entering, is absorbed and scattered on the way, bends again or bounces on leaving (Snell, Fresnel, Beer). */
export const clearFragment = `${camera}${light}
in vec3 P,N,R;flat in float L;uniform sampler2D picture,depthMap,back,wet;uniform vec3 absorb[16],glow;uniform float refraction[16],haze[16],liquid;uniform vec3 vessel;out vec4 color;
float w(ivec2 p){return texelFetch(wet,clamp(p,ivec2(0),textureSize(wet,0)-1),0).x;}
vec3 place(ivec2 p,float z){vec2 q=(vec2(p)+.5)/vec2(textureSize(wet,0))*2.-1.;return eye+(right*q.x*spread.x+up*q.y*spread.y+forward)*z;}
vec2 screen(vec3 p){vec3 d=p-eye;return vec2(dot(d,right),dot(d,up))/spread/dot(d,forward)*.5+.5;}
float fresnel(float c,float a,float b){float s=a/b*sqrt(max(0.,1.-c*c));if(s>=1.)return 1.;float t=sqrt(1.-s*s),x=(a*c-b*t)/(a*c+b*t),y=(a*t-b*c)/(a*t+b*c);return .5*(x*x+y*y);}
vec3 around(vec3 d){return d.y>0.||dark>.5?sky(d):mix(vec3(.52,.53,.53),vec3(.70,.71,.71),pow(1.+d.y,2.));}
void main(){if(hidden(P))discard;int s=int(L+.1);bool fresh=fract(L+.1)>.4;bool soft=!fresh&&fract(L+.1)>.3;vec3 ray=normalize(P-eye),n=normalize(N);float k=refraction[s];
if(soft){ivec2 p=ivec2(gl_FragCoord.xy),X=ivec2(3,0),Y=ivec2(0,3);float z0=w(p),a=w(p+X),b=w(p-X),u=w(p+Y),d=w(p-Y);vec3 c0=place(p,z0),dx=abs(a-z0)<abs(z0-b)?place(p+X,a)-c0:c0-place(p-X,b),dy=abs(u-z0)<abs(z0-d)?place(p+Y,u)-c0:c0-place(p-Y,d);
if(z0<50.&&length(dx)<.05&&length(dy)<.05){vec3 m=normalize(cross(dx,dy));if(dot(m,ray)>0.)m=-m;n=normalize(m+n*.12);}}
float rough=liquid>.5?0.:fresh?.10:.018;n=normalize(n+(vec3(noise(R*90.),noise(R*90.+31.),noise(R*90.+57.))-.5)*rough);if(dot(n,ray)>0.)n=normalize(n-ray*dot(n,ray)*1.01);
vec3 in_=refract(ray,n,1./k);ivec2 q=ivec2(gl_FragCoord.xy);vec4 b=texelFetch(back,q,0);float z=dot(P-eye,forward);if(b.w<z-.004||(liquid>.5&&b.w<z+.004&&dot(b.xyz,ray)<0.))b=vec4(0.,-1.,0.,60.);
float slope=max(dot(in_,forward),.2),way=max(b.w-z,.001)/slope;
// The bent ray meets what the picture shows at its own end, not at the start: two corrections are enough.
bool stopped=false;vec2 u=screen(P);for(int i=0;i<3;i++){float solid=distanceOf(texture(depthMap,u).x);stopped=solid<b.w+.006;float to=stopped?solid:b.w;if(to<z-.004){stopped=true;break;}way=max(to-z,.001)/slope;u=clamp(screen(P+in_*way),vec2(.002),vec2(.998));}
if(distanceOf(texture(depthMap,u).x)<z-.004){u=screen(P);way=max(min(distanceOf(texelFetch(depthMap,q,0).x),b.w)-z,.001)/slope;}
vec3 out_=P+in_*way,through;
if(stopped)through=texture(picture,u).rgb;
else{vec3 m=soft?normalize(n*.85-normalize(b.xyz)*.15):-normalize(b.xyz),go=refract(in_,m,k);float f=fresnel(clamp(dot(-in_,m),0.,1.),k,1.);vec3 back_=reflect(in_,m),mirror=around(back_);
if(back_.y<-.02){vec2 v=screen(out_+back_*(out_.y/-back_.y));if(all(greaterThan(v,vec2(.002)))&&all(lessThan(v,vec2(.998))))mirror=texture(picture,v).rgb;}
if(dot(go,go)<.5)through=mirror*.92;else{float solid=distanceOf(texture(depthMap,u).x);vec2 e=screen(out_+go*max(solid-b.w,0.)/max(dot(go,forward),.2));bool off=any(lessThan(e,vec2(.002)))||any(greaterThan(e,vec2(.998)));vec3 seen=off?around(go):texture(picture,e).rgb;through=mix(seen,mirror,f);}}
vec3 kept=exp(-absorb[s]*way);through=through*kept+glow*liquid*(1.-kept)*1.6;
vec3 c=R+in_*way*.5;float bubbles=smoothstep(.35,.95,noise(c*vec3(34.,11.,34.))*.6+noise(c*90.)*.4),milk=.6*(1.-exp(-haze[s]*way*(.35+1.5*bubbles)));if(fresh)milk=max(milk,.32+.3*noise(R*60.));
float rime=clamp((fract(L+.1)-.1)/.18,0.,1.);// no hoarfrost where ice is frozen to the glass: air does not get there
vec3 gap=mix(P,vessel-P,step(0.,N));if(N.y>0.)gap.y=1.;vec3 facing=smoothstep(.6,.85,abs(normalize(N)))*(1.-smoothstep(.004,.012,gap));rime*=1.-max(facing.x,max(facing.y,facing.z));
if(!fresh&&!soft&&rime>.02)milk=max(milk,smoothstep(0.,.3,rime*(.5+noise(R*160.)*.6+noise(R*600.)*.4))*1.1);
float day=lit(P+n*.004);vec3 white=vec3(.95,.97,1.)*daylight(P,normalize(n+vec3(0,.8,0)),day);vec3 inside=mix(through,white,milk*.8);
vec3 h=normalize(toward(P)-ray);color=vec4(mix(inside,sky(reflect(ray,n)),fresnel(clamp(dot(-ray,n),0.,1.),1.,k))+vec3(1.,.96,.9)*pow(max(dot(n,h),0.),fresh?60.:260.)*(fresh?.35:1.3)*day*min(power_(P),2.),1);}`;

/** Broken crumbs: the same small stone, turned and scaled. */
export const crumbVertex = `${camera}
layout(location=0) in vec3 corner;layout(location=1) in vec3 normal;layout(location=2) in vec4 ball;layout(location=3) in vec4 turn;layout(location=4) in float look;layout(location=5) in float heat;
out vec3 P,N,R;flat out float L,K;vec3 spin(vec3 v){vec3 q=turn.yzw;return v+2.*cross(q,cross(q,v)+turn.x*v);}
void main(){K=heat;R=corner*ball.w+float(gl_InstanceID%97)*.37;P=ball.xyz+spin(corner)*ball.w*1.12;N=spin(normal);L=look+.5;gl_Position=project(P);}`;

/** The vessel: four sheets of hardened glass without a lid. Each throws back a part of the light (Fresnel, both faces); at the
 *  borders one looks along the sheet, and there glass is green with iron. */
const panes = `
uniform vec3 vessel;uniform float panes;
vec4 pane(vec3 ray,bool far){vec3 a=-eye/ray,b=(vessel-eye)/ray,lo=min(a,b),hi=max(a,b);float in_=max(max(lo.x,lo.y),lo.z),out_=min(min(hi.x,hi.y),hi.z);if(in_>=out_||(!far&&in_<0.))return vec4(0);
float t=far?out_:in_;vec3 m=far?hi:lo;if(t==m.y)return vec4(0);vec3 n=t==m.x?vec3(1,0,0):vec3(0,0,1),p=eye+ray*t;if(dot(n,ray)>0.)n=-n;
float side=n.x!=0.?min(p.z,vessel.z-p.z):min(p.x,vessel.x-p.x),top=vessel.y-p.y,w=t*spread.y*.0022,edge=max(1.-smoothstep(.008-w,.008+w,side),1.-smoothstep(.008-w,.008+w,top));
float r=.043+.957*pow(1.-max(dot(-ray,n),0.),5.),f=2.*r/(1.+r);vec3 glow=sky(reflect(ray,n))*f,green=vec3(.34,.62,.53)*(lamp>.5?.2+min(.35*power_(p),.8):.95);
if(far)f*=.6,glow*=.6;return vec4(mix(glow,green*.62,edge),mix(f,.62,edge));}`;
export const paneFragment = `${camera}${light}${panes}
in vec2 at;out vec4 color;
void main(){vec3 ray=normalize(right*at.x*spread.x+up*at.y*spread.y+forward);color=pane(ray,true);if(color.a<=0.)discard;vec3 a=-eye/ray,b=(vessel-eye)/ray,hi=max(a,b);gl_FragDepth=depthOf(min(min(hi.x,hi.y),hi.z)*dot(ray,forward));}`;

/** A true sphere, drawn on a ball of triangles just around it: the triangles tell the depth, so the video card can skip what is hidden before it is painted. */
export const sphereVertex = `${camera}
layout(location=0) in vec3 at;layout(location=2) in vec4 ball;layout(location=3) in vec4 turn;layout(location=4) in float look;layout(location=5) in float heat;out vec3 P;flat out vec4 B,T;flat out float L,K;
void main(){K=heat;B=ball;T=turn;L=look;P=ball.xyz+at*ball.w;gl_Position=project(P);}`;
export const sphereFragment = `${camera}${light}${matter}${mirrors}
in vec3 P;flat in vec4 B,T;flat in float L,K;out vec4 color;
vec3 unspin(vec3 v){vec3 q=-T.yzw;return v+2.*cross(q,cross(q,v)+T.x*v);}
void main(){vec3 o=parallel>.5?P-forward*2.:eye,d=parallel>.5?forward:normalize(P-eye),m=o-B.xyz;float b=dot(m,d),h=b*b-dot(m,m)+B.w*B.w;if(h<0.)discard;
if(hidden(o+d*(-b-sqrt(h))))discard;vec3 p=o+d*(-b-sqrt(h)),n=(p-B.xyz)/B.w;if(plain>.5){color=vec4(1);return;}
int s=int(L+.1);if(looks[s]==7){color=vec4(mirror(n,d,p,vec3(0),true),1);return;}vec3 r=unspin(n);float K_=warmth_(K,r*B.w);color=vec4(dewy(surface(looks[s],fract(L+.1)>.5?mix(vec3(.05),vec3(.55,.53,.5),smoothstep(.2,.8,fract(sin(dot(floor(r*3.),vec3(12.9,78.2,37.7)))*4375.))):colors[s]*(1.-.25*smoothstep(.02,.0,abs(r.y))),r*B.w,n,d,p,false),n,d,r*B.w,p,K_)*(1.-.75*smoothstep(900.,1300.,K_))+glow(K_),1);}`;

/** Sand: every computed grain is shown as a handful of finer ones, which move and turn with it. */
export const sandVertex = `${camera}
layout(location=2) in vec4 ball;layout(location=3) in vec4 turn;layout(location=4) in float look;uniform float pixels,share;out vec3 C;flat out float R,L,H;
vec3 spin(vec3 v){vec3 q=turn.yzw;return v+2.*cross(q,cross(q,v)+turn.x*v);}float h1(float x){return fract(sin(x)*43758.5453);}
void main(){float id=float(gl_InstanceID)*13.+float(gl_VertexID);float a=h1(id*1.17)*6.2832,z=h1(id*2.31)*2.-1.,r=pow(h1(id*3.73),.4)*1.12;
vec3 e=vec3(cos(a)*sqrt(1.-z*z),z,sin(a)*sqrt(1.-z*z))*r;bool ash=fract(look)>.5;C=ball.xyz+(ash?vec3(e.x*3.,(e.y*.5-.6),e.z*3.):spin(e))*ball.w;R=ball.w*share*(.75+.5*h1(id*5.1))*(ash?.9:1.);H=h1(id*7.7);L=look;vec4 p=project(C);gl_Position=p;gl_PointSize=max(1.5,2.*R*pixels/(parallel>.5?1.:p.w));}`;
export const sandFragment = `${camera}${light}
in vec3 C;flat in float R,L,H;uniform vec3 colors[16];out vec4 color;
void main(){vec2 q=gl_PointCoord*2.-1.;float k=1.-dot(q,q);if(k<0.)discard;vec3 n=right*q.x-up*q.y-forward*sqrt(k);vec3 p=C+n*R;if(hidden(p))discard;gl_FragDepth=depthOf(dot(p-eye,forward));if(plain>.5){color=vec4(1);return;}
vec3 base=colors[int(L+.1)]*(.70+.5*H);base=mix(base,vec3(.93,.88,.78),step(.86,H)*.7);base=mix(base,vec3(.42,.30,.20),step(H,.10)*.7);if(fract(L)>.5)base=H<.12?vec3(.07):mix(vec3(.40,.39,.37),vec3(.72,.71,.68),H);  // ash of wood, with crumbs of coal in it
color=vec4(shine(base,n,normalize(p-eye),p+toward(p)*.006,.10,18.),1);}`;

export const screenVertex = `out vec2 at;void main(){vec2 p=vec2(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.);at=p;gl_Position=vec4(p,0,1);}`;

/** Floor and sky, drawn behind everything. */
export const groundFragment = `${camera}${light}
in vec2 at;uniform vec3 vessel;out vec4 color;
void main(){vec3 ray=normalize(right*at.x*spread.x+up*at.y*spread.y+forward);vec3 c=sky(ray);gl_FragDepth=1.;if(lamp>.5){vec3 d=sunEye-eye;float t=dot(d,ray),off=length(d-ray*t);if(t>0.&&off<.03){color=vec4(1.,.95,.82,1.);gl_FragDepth=min(.99998,depthOf(t*dot(ray,forward)));return;}c+=vec3(1.,.85,.6)*.02/(1.+off*off*900.)*step(0.,t);}
if(ray.y<0.&&dark<.5){float t=-eye.y/ray.y;vec3 g=eye+ray*t;vec2 w=fwidth(g.xz),q=abs(fract(g.xz/.2+.5)-.5)*.2;float line=max(1.-smoothstep(.0006,.0006+w.x*1.3,q.x),1.-smoothstep(.0006,.0006+w.y*1.3,q.y))*exp(-t*.25);
bool inside=all(greaterThan(g.xz,vec2(0)))&&all(lessThan(g.xz,vessel.xz));vec3 f=(inside?vec3(.74,.74,.72):vec3(.60,.61,.61))*(1.-.16*line);
c=mix(shine(f,vec3(0,1,0),ray,g,.0,1.),sky(vec3(ray.x,.02,ray.z)),1.-exp(-max(t-3.,0.)*.12));gl_FragDepth=min(.99999,depthOf(t*dot(ray,forward)));}
color=vec4(c,1);}`;

export const dropVertex = `${camera}
layout(location=0) in vec4 at;uniform float pixels;out vec3 C;flat out float radius;void main(){vec4 p=project(at.xyz);C=at.xyz;radius=at.w;gl_Position=p;gl_PointSize=2.*radius*pixels/p.w;}`;
export const dropDepthFragment = `${camera}
in vec3 C;flat in float radius;uniform sampler2D depthMap;out float z;
void main(){vec2 q=gl_PointCoord*2.-1.;float k=1.-dot(q,q);if(k<0.)discard;z=dot(C-eye,forward)-radius*sqrt(k);if(z>distanceOf(texelFetch(depthMap,ivec2(gl_FragCoord.xy),0).x)+radius*.4)discard;gl_FragDepth=depthOf(z);}`;
export const smoothFragment = `
uniform sampler2D source;uniform ivec2 along;uniform float radius,pixels;out float result;
void main(){ivec2 p=ivec2(gl_FragCoord.xy),end=textureSize(source,0)-1;float z=texelFetch(source,p,0).x;result=z;if(z>50.)return;
float r=clamp(radius*pixels/z,1.,14.),sum=z,weight=1.;
for(int i=1;i<=int(ceil(r));i++){float a=texelFetch(source,clamp(p+along*i,ivec2(0),end),0).x,b=texelFetch(source,clamp(p-along*i,ivec2(0),end),0).x;
if(a>50.||b>50.)break;float m=2.*a*b/(a+b);if(abs(m-z)>radius*.9)continue;float w=2.*exp(-2.*float(i*i)/(r*r));sum+=m*w;weight+=w;}
result=sum/weight;}`;

/** The finished picture with lone drops over it: each bends what is behind it and mirrors the sky. */
export const dropsFragment = `${camera}${light}${panes}
in vec2 at;uniform sampler2D picture,depthMap,drops;out vec4 color;
void main(){ivec2 px=ivec2(gl_FragCoord.xy);vec2 uv=at*.5+.5;vec3 c=texture(picture,uv).rgb;float z=texelFetch(drops,px,0).x;
if(z<50.&&z<distanceOf(texelFetch(depthMap,px,0).x)){vec3 ray=normalize(right*at.x*spread.x+up*at.y*spread.y+forward);ivec2 X=ivec2(1,0),Y=ivec2(0,1);float a=texelFetch(drops,px+X,0).x,b=texelFetch(drops,px-X,0).x,u=texelFetch(drops,px+Y,0).x,d=texelFetch(drops,px-Y,0).x;
vec2 g=vec2(clamp((abs(a-z)<abs(b-z)?a-z:z-b)*400.,-1.2,1.2),clamp((abs(u-z)<abs(d-z)?u-z:z-d)*400.,-1.2,1.2));vec3 n=normalize(-forward-right*g.x-up*g.y);
c=mix(texture(picture,clamp(uv-g*.012,vec2(.002),vec2(.998))).rgb,sky(reflect(ray,n)),.06+.6*pow(1.-max(dot(-ray,n),0.),3.))+vec3(1)*pow(max(dot(n,normalize(toward(eye+ray*z)-ray)),0.),120.)*.8;}
if(panes>.5){vec4 g=pane(normalize(right*at.x*spread.x+up*at.y*spread.y+forward),false);c=c*(1.-g.a)+g.rgb;}
color=vec4(pow(c,vec3(1./1.08)),1);}`;

/** Marks where a mirror is seen, and tones what is seen in it: silver and glass take a part of the light. */
export const markFragment = `${camera}
in vec3 P,N,R;flat in float L,K;void main(){if(hidden(P))discard;}`;
/** Mist, smoke and flame: the ray goes through the block of air and gathers what is on its way. */
export const gasFragment = `precision highp sampler3D;${camera}${light}
in vec2 at;uniform sampler3D gas;uniform sampler2D depthMap;uniform vec3 block;out vec4 color;
vec3 hot(float t){if(t<700.)return vec3(0);return vec3(2.75e6,3.97e6,8.2e6)*exp(-14388./(vec3(.61,.555,.465)*t))*(lamp>.5?200.:2.);}
void main(){vec3 ray=right*at.x*spread.x+up*at.y*spread.y+forward;float long_=length(ray);ray/=long_;
vec3 a=(vec3(0)-eye)/ray,b=(block-eye)/ray,lo=min(a,b),hi=max(a,b);float from=max(max(lo.x,max(lo.y,lo.z)),0.),to=min(hi.x,min(hi.y,hi.z));
to=min(to,distanceOf(texelFetch(depthMap,ivec2(gl_FragCoord.xy),0).x)*long_);if(to<=from)discard;
const int N=40;float d=(to-from)/float(N),t=from+d*fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))));vec3 sum=vec3(0),fire=vec3(0);float free=1.;
vec3 sunny=lamp>.5?vec3(1.,.86,.66):vec3(1.,.97,.90),airy=lamp>.5?vec3(.085,.075,.062)*1.6:vec3(.50,.56,.64);
float ahead=lamp>.5?.0:pow(max(dot(ray,sun),0.),6.);  // droplets throw light mostly forward
for(int i=0;i<N;i++){vec3 p=eye+ray*t;t+=d;vec4 g=texture(gas,p/block);if(g.x+g.y<.004)continue;
float mist=-log(1.-min(g.x,.996))/.05,soot=-log(1.-min(g.y,.996))/.05,stop=1.-exp(-(mist+soot)*d),white=mist/(mist+soot+1e-5);
float light_=g.w*(lamp>.5?power_(p)*.6:.62+.5*ahead);if(lamp>.5)light_/=1.+light_;vec3 c=mix(vec3(.10),vec3(1.),white)*(sunny*light_+airy*(.55+.45*g.w));
sum+=free*stop*c;fire+=free*stop*(1.-white)*hot(300.+g.z*2200.);free*=1.-stop;if(free<.01)break;}
// light adds up along the ray; only then is it brought to what the eye bears
fire=pow(fire*1.3/(1.+fire.r),vec3(.4545));float most=clamp(max(fire.r,1.-free),0.,1.);color=vec4(sum+fire,most);}`;
/**
 * Droplets settled on the glass. While they are finer than a tenth of a millimetre they only turn light aside, and glass looks
 * white; when they have grown together each can be seen, and glass between them is clear again.
 */
export const filmFragment = `${camera}${light}
in vec2 at;uniform sampler2D film,depthMap;uniform vec3 colors[16],vessel;uniform vec4 wide;uniform vec2 patch_;uniform float near_;out vec4 color;
vec2 rough(vec2 p){return fract(sin(vec2(dot(p,vec2(127.1,311.7)),dot(p,vec2(269.5,183.3))))*43758.5453);}
void main(){vec3 ray=right*at.x*spread.x+up*at.y*spread.y+forward,a=-eye/ray,b=(vessel-eye)/ray,lo=min(a,b),hi=max(a,b);
float in_=max(max(lo.x,lo.y),lo.z),out_=min(min(hi.x,hi.y),hi.z);if(in_>=out_)discard;bool front=near_>.5;float t=front?in_:out_;if(t<=0.)discard;vec3 m=front?lo:hi;if(t==m.y)discard;
if(distanceOf(texelFetch(depthMap,ivec2(gl_FragCoord.xy),0).x)<t*.995)discard;
vec3 p=eye+ray*t;bool side=t==m.x;float u=side?p.z:p.x,all=wide.x+wide.y+wide.z+wide.w;int wall=(side?0:2)+((side?p.x>vessel.x*.5:p.z>vessel.z*.5)?1:0);
float from=wall==0?0.:wall==1?wide.x:wall==2?wide.x+wide.y:wide.x+wide.y+wide.z;
vec2 spot=vec2(from+clamp(u/patch_.x,.5,wide[wall]-.5),p.y/patch_.x);float q=texture(film,spot/vec2(all,patch_.y)).r;if(q<.004)discard;
int of=int(texelFetch(film,ivec2(spot),0).g*255.+.5);
float kg=q*q*.1,white=1.-exp(-kg/.0012),grown=smoothstep(.012,.05,kg);
// a drop of about 2 mm in every patch of 3 mm, drawn only where a pixel is finer than it
vec2 c=vec2(u,p.y)/.003,cell=floor(c),r=rough(cell);float size=.18+.27*q*r.x;vec2 d=(fract(c)-.5-(r-.5)*.4);float px=length(fwidth(p))/.003,bead=(1.-smoothstep(size-px,size+px,length(d)))*grown*clamp(1.4-px*2.6,0.,1.);
float lit=lamp>.5?min(power_(p)*.5,.8)+.05:.80;vec3 tint=lamp>.5?vec3(1.,.87,.68):vec3(.93,.97,1.);
float haze=white*mix(.42,.17,grown);float shine=bead*(.35+.9*smoothstep(.05,.3,d.y*-1.+.05));
// a film of what is not clear hides the glass by its own thickness
if(of>0){float hides=1.-exp(-kg/.025);color=vec4((colors[of-1]*lit+vec3(shine*.3*step(.0,d.y)))*hides,hides);return;}
float alpha=clamp(haze+bead*.28,0.,.8);color=vec4(tint*lit*(haze+shine*.45*step(.0,d.y)+bead*.05),alpha);}`;
export const toneFragment = `uniform vec3 tone;out vec4 color;void main(){color=vec4(tone,1);}`;

/**
 * Floor, sky and walls without a depth of their own, painted last. A shader that writes depth is run for every pixel before the
 * card learns whether the pixel is seen; without it only what is seen is computed. The floor tells its depth apart, as a sheet.
 */
const depthless = (fragment: string) => fragment.replace(/gl_FragDepth=[^;]*;/g, "");
export const farGroundFragment = depthless(groundFragment);
export const farPaneFragment = depthless(paneFragment);
export const floorVertex = `${camera}
out vec3 P;void main(){P=vec3(gl_VertexID==1?300.:-100.,0,gl_VertexID==2?300.:-100.);gl_Position=project(P);}`;
export const floorFragment = `${camera}
in vec3 P;void main(){if(hidden(P))discard;}`;
/** The same as a mirror shows them: painted on the mirror itself. */
export const windowVertex = `${camera}
layout(location=0) in vec3 at;out vec3 W;void main(){W=at;gl_Position=project(at);}`;
const onGlass = (fragment: string) => depthless(fragment).replace("in vec2 at;", "in vec3 W;").replace("normalize(right*at.x*spread.x+up*at.y*spread.y+forward)", "normalize(W-eye)");
export const windowGroundFragment = onGlass(groundFragment);
export const windowPaneFragment = onGlass(paneFragment);

/** What each place of the floor sees of the sky. */
export const floorSkyFragment = `${camera}${light}
in vec2 at;out vec4 color;void main(){color=vec4(open_(vec3(plan.x+at.x*plan.z,0,plan.y+at.y*plan.z),vec3(0,1,0)));}`;

/** For shadows only the depth is wanted: nothing is computed about colour. */
export const depthFragment = `void main(){}`;
