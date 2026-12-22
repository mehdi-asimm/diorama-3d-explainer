/* diorama.h - a small CPU ray tracer for toy-style 3D explainer films.
   A scene file includes this header, fills in four callbacks and calls diorama_main().
   See references/engine.md for the full guide. No GPU, no libraries beyond libc/OpenMP. */
#ifndef DIORAMA_H
#define DIORAMA_H
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <omp.h>
typedef struct{float x,y,z;}V;
#define PI 3.14159265f
static inline V v(float a,float b,float c){V r={a,b,c};return r;}
static inline V add(V a,V b){return v(a.x+b.x,a.y+b.y,a.z+b.z);}
static inline V sub(V a,V b){return v(a.x-b.x,a.y-b.y,a.z-b.z);}
static inline V mul(V a,float s){return v(a.x*s,a.y*s,a.z*s);}
static inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static inline V crs(V a,V b){return v(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);}
static inline float len(V a){return sqrtf(dot(a,a));}
static inline V nrm(V a){return mul(a,1/sqrtf(dot(a,a)+1e-20f));}
static inline float cl(float a){return a<0?0:a>1?1:a;}
static inline float mix(float a,float b,float t){return a+(b-a)*t;}
static inline V mx(V a,V b,float t){return add(mul(a,1-t),mul(b,t));}
static inline float ss(float a,float b,float x){x=cl((x-a)/(b-a));return x*x*(3-2*x);}      /* smoothstep: ss(b,a,x) with b>a runs 1->0 */
static inline float ease(float t){t=cl(t);return t*t*t*(t*(t*6-15)+10);}                      /* slow-fast-slow, for travel */
static inline float pop(float t){t=cl(t);float u=t-1;return 1+2.9f*u*u*u+1.9f*u*u;}           /* overshoots then settles, for arrivals */
static float hs(int x,int y,int z){unsigned h=x*374761393u+y*668265263u+z*2147483647u;h=(h^(h>>13))*1274126177u;h^=h>>16;return (h&0xffffff)/16777216.f;} /* repeatable random 0..1 */
static float ns(V p){int X=floorf(p.x),Y=floorf(p.y),Z=floorf(p.z);float a=p.x-X,b=p.y-Y,c=p.z-Z;a=a*a*(3-2*a);b=b*b*(3-2*b);c=c*c*(3-2*c);
#define H_(i,j,k) hs(X+i,Y+j,Z+k)
 return mix(mix(mix(H_(0,0,0),H_(1,0,0),a),mix(H_(0,1,0),H_(1,1,0),a),b),mix(mix(H_(0,0,1),H_(1,0,1),a),mix(H_(0,1,1),H_(1,1,1),a),b),c);}
static float fbm(V p){return ns(p)*.6f+ns(mul(p,2.1f))*.27f+ns(mul(p,4.3f))*.13f;}            /* soft noise 0..1, mean ~.5 */
static V hex(unsigned h){return v(powf((h>>16&255)/255.f,2.2f),powf((h>>8&255)/255.f,2.2f),powf((h&255)/255.f,2.2f));}

/* ---------- the scene supplies these ---------- */
enum{LAND,PLANET};
static void scene_setup(void);                                   /* set W_MODE, W_EXT, W_HMAX, palette */
static float scene_height(V p);                                  /* LAND: height at p.x,p.z (sea = 0). PLANET: height above radius 1 in direction p */
static V scene_color(V p,float h,float slope,float t,float*em);  /* ground colour; set *em 0..1 to make it glow */
static void scene_frame(float t);                                /* camera, light, sky, and every object for this moment */

/* ---------- world settings (set in scene_setup or scene_frame) ---------- */
static int W_MODE=LAND;
static float W_EXT=8,W_HMAX=1.6f,W_FOG=22;      /* LAND half-width, tallest terrain, fog distance */
static float W_GROW=1;                          /* scales all terrain height (animate to make land rise) */
static int W_WATER=1;                           /* 0 removes the sea */
static V SEA_DEEP,SEA_SHALLOW,SKY,SKY_LOW;      /* linear colours: always pass through hex() */
static V SUN_DIR={.50f,.72f,.62f};
static V SUN_POS;static float SUN_R=0;static V SUN_COL; /* visible sun; SUN_R=0 hides it */

/* ---------- camera ---------- */
static V EYE,TGT;static float FOV=30,SHX=0,SHY=0; /* SHX/SHY slide the picture in 1080p pixels: +SHX moves the subject right, to free the left for text */
typedef struct{float t;V eye,tgt;float fov,shx,shy;}CamKey;
/* smooth, overshoot-limited curve through values */
static float curve(const float*T,const float*Y,int n,float t){int i=0;if(t<=T[0])return Y[0];if(t>=T[n-1])return Y[n-1];while(i<n-2&&t>=T[i+1])i++;float dt=T[i+1]-T[i],u=(t-T[i])/dt,s=(Y[i+1]-Y[i])/dt;
 float m0=i?(Y[i+1]-Y[i-1])/(T[i+1]-T[i-1]):0,m1=i<n-2?(Y[i+2]-Y[i])/(T[i+2]-T[i]):0;if(s*m0<=0)m0=0;if(s*m1<=0)m1=0;if(fabsf(m0)>2.2f*fabsf(s))m0=2.2f*s;if(fabsf(m1)>2.2f*fabsf(s))m1=2.2f*s;
 float a=u*u,b=a*u;return (2*b-3*a+1)*Y[i]+(b-2*a+u)*m0*dt+(-2*b+3*a)*Y[i+1]+(b-a)*m1*dt;}
static void camera(const CamKey*k,int n,float t){float T[64],Y[64];float o[9];if(n>64)n=64;for(int c=0;c<9;c++){for(int i=0;i<n;i++){T[i]=k[i].t;const float*f=&k[i].eye.x;Y[i]=f[c];}o[c]=curve(T,Y,n,t);}EYE=v(o[0],o[1],o[2]);TGT=v(o[3],o[4],o[5]);FOV=o[6];SHX=o[7];SHY=o[8];}
#define CAMERA(keys,t) camera(keys,sizeof(keys)/sizeof(keys[0]),t)
static void shake(float amount,float t){SHX+=amount*(ns(v(t*17,3,1))-.5f)*2;SHY+=amount*(ns(v(t*17,9,5))-.5f)*2;}
/* light that keeps its angle to the camera: use it in PLANET mode or whenever the camera orbits */
static void light_from_camera(float right,float up,float back){V f=nrm(sub(TGT,EYE)),r=nrm(crs(f,v(0,1,0))),u=crs(r,f);SUN_DIR=nrm(add(add(mul(r,right),mul(u,up)),mul(f,-back)));}
/* put the visible sun at a 1080p pixel position, at a distance from the eye */
static void sun_at(float px,float py,float dist,float radius_px,V col){V f=nrm(sub(TGT,EYE)),r=nrm(crs(f,v(0,1,0))),u=crs(r,f);float F=540/tanf(FOV*PI/360);SUN_POS=add(EYE,mul(add(f,add(mul(r,(px-960-SHX)/F),mul(u,-(py-540-SHY)/F))),dist));SUN_R=radius_px/F*dist;SUN_COL=col;}

/* ---------- objects: call these from scene_frame, every frame ---------- */
enum{O_SPH,O_CONE,O_BOX};
typedef struct{int k;V a,b;float ra,rb;V col;float em;V ax,ay,az,h;V bc;float br;int sh;}Obj;
#define MAXO 16000
static Obj OB[MAXO];static int NO=0;static int SHADOW=1; /* set SHADOW=0 before tiny particles: faster, cleaner */
static void ball(V c,float r,V col,float em){if(NO>=MAXO||r<.0005f)return;OB[NO++]=(Obj){.k=O_SPH,.a=c,.ra=r,.col=col,.em=em,.bc=c,.br=r,.sh=SHADOW};}
/* tapered capsule from a (radius ra) to b (radius rb): trunks, limbs, drops, columns, arrows, smoke trails */
static void cone(V a,V b,float ra,float rb,V col,float em){if(NO>=MAXO||(ra<.0005f&&rb<.0005f))return;float l=len(sub(b,a));if(l<=fabsf(ra-rb)*1.02f){ball(ra>rb?a:b,fmaxf(ra,rb),col,em);return;}V c=mul(add(a,b),.5f);OB[NO++]=(Obj){.k=O_CONE,.a=a,.b=b,.ra=ra,.rb=rb,.col=col,.em=em,.bc=c,.br=l/2+fmaxf(ra,rb),.sh=SHADOW};}
/* box: half sizes, turned by yaw around y */
static void box(V c,float hx,float hy,float hz,float yaw,V col,float em){if(NO>=MAXO||hx<=0||hy<=0||hz<=0)return;float q=cosf(yaw),s=sinf(yaw);OB[NO++]=(Obj){.k=O_BOX,.a=c,.col=col,.em=em,.ax=v(q,0,-s),.ay=v(0,1,0),.az=v(s,0,q),.h=v(hx,hy,hz),.bc=c,.br=sqrtf(hx*hx+hy*hy+hz*hz),.sh=SHADOW};}
/* same, along any three perpendicular unit axes: use it to stand boxes on a planet */
static void box_axes(V c,V ax,V ay,V az,float hx,float hy,float hz,V col,float em){box(c,hx,hy,hz,0,col,em);if(NO){Obj*o=&OB[NO-1];o->ax=ax;o->ay=ay;o->az=az;}}
/* puffy cloud; grow 0..1 inflates it puff by puff */
static void cloud(V c,V right,V up,float s,V col,float grow,float t,int seed){V fw=crs(right,up);static const float C[15][4]={{0,0,0,.150},{.15,-.01,.02,.120},{-.15,-.01,-.02,.122},{.07,.07,.06,.115},{-.08,.07,-.05,.120},{.27,-.03,0,.082},{-.27,-.03,.01,.085},{.02,0,-.12,.110},{-.02,-.01,.13,.108},{.16,-.02,-.09,.09},{-.17,-.02,.10,.09},{0,.12,.02,.09},{.19,-.02,.09,.085},{-.18,-.02,-.10,.085},{.35,-.04,.03,.05}};
 for(int i=0;i<15;i++){float g=pop(grow*2.4f-i*.093f);if(grow*2.4f-i*.093f<=0)continue;V p=add(c,add(mul(right,C[i][0]*s),add(mul(up,C[i][1]*s),mul(fw,C[i][2]*s))));ball(p,C[i][3]*s*g*(1+.03f*sinf(t*2.1f+i+seed)),col,.35f);}}
static void tree(V base,V up,float s,V leaf){cone(base,add(base,mul(up,s*.9f)),s*.13f,s*.10f,hex(0x8A5A3C),0);ball(add(base,mul(up,s*1.35f)),s*.62f,leaf,0);}
static void pine(V base,V up,float s,V leaf){cone(base,add(base,mul(up,s*.5f)),s*.12f,s*.10f,hex(0x8A5A3C),0);for(int i=0;i<3;i++)cone(add(base,mul(up,s*(.55f+i*.42f))),add(base,mul(up,s*(1.05f+i*.42f))),s*(.50f-i*.12f),s*.05f,leaf,0);}

/* little gabled house, s = width; stands along any up direction */
static void house(V base,V up,float s,float yaw,V wall,V roof){V r=nrm(crs(up,fabsf(up.y)<.95f?v(0,1,0):v(0,0,1))),f=crs(r,up);V a=add(mul(r,cosf(yaw)),mul(f,sinf(yaw))),z=crs(a,up);
 box_axes(add(base,mul(up,s*.38f)),a,up,z,s*.5f,s*.42f,s*.44f,wall,0);box_axes(add(base,mul(up,s*.80f)),nrm(add(a,up)),nrm(sub(up,a)),z,s*.35f,s*.35f,s*.435f,wall,0);for(int k=-1;k<2;k+=2){V e=mul(a,k),d=nrm(sub(e,up)),n=nrm(add(e,up));box_axes(add(add(base,mul(up,s*1.34f)),mul(d,s*.42f)),d,n,crs(d,n),s*.46f,s*.045f,s*.52f,roof,0);}for(int k=-1;k<2;k+=2)box_axes(add(base,add(mul(up,s*.24f),mul(z,k*s*.44f))),a,up,z,s*.10f,s*.18f,s*.02f,hex(0x3A2C6F),0);}

/* ---------- baked terrain ---------- */
#define LN 2048
#define CM 1100
static float*HM;
typedef struct{int k;float a,b;int n;}CI;
static V face(int f,float a,float b){return f==0?v(1,a,b):f==1?v(-1,a,b):f==2?v(a,1,b):f==3?v(a,-1,b):f==4?v(a,b,1):v(a,b,-1);}
static void bake(void){if(W_MODE==LAND){HM=malloc(sizeof(float)*LN*(size_t)LN);
#pragma omp parallel for schedule(dynamic,16)
 for(int j=0;j<LN;j++)for(int i=0;i<LN;i++)HM[j*(size_t)LN+i]=scene_height(v((2.f*i/(LN-1)-1)*W_EXT,0,(2.f*j/(LN-1)-1)*W_EXT));}
 else{HM=malloc(sizeof(float)*6*(size_t)CM*CM);
#pragma omp parallel for schedule(dynamic,16)
 for(int q=0;q<6*CM;q++)for(int i=0;i<CM;i++)HM[q*(size_t)CM+i]=scene_height(nrm(face(q/CM,2.f*i/(CM-1)-1,2.f*(q%CM)/(CM-1)-1)));}}
static inline float hland(float x,float z){float a=(x/W_EXT+1)*.5f*(LN-1),b=(z/W_EXT+1)*.5f*(LN-1);if(a<0||b<0||a>=LN-1||b>=LN-1)return -.5f;int i=a,j=b;a-=i;b-=j;const float*p=HM+j*(size_t)LN+i;return mix(mix(p[0],p[1],a),mix(p[LN],p[LN+1],a),b)*W_GROW;}
static inline float hsph(V d){float ax=fabsf(d.x),ay=fabsf(d.y),az=fabsf(d.z),a,b;int f;if(ax>=ay&&ax>=az){f=d.x<0;a=d.y/ax;b=d.z/ax;}else if(ay>=az){f=2+(d.y<0);a=d.x/ay;b=d.z/ay;}else{f=4+(d.z<0);a=d.x/az;b=d.y/az;}
 a=(a+1)*.5f*(CM-1);b=(b+1)*.5f*(CM-1);int i=a,j=b;if(i>CM-2)i=CM-2;if(j>CM-2)j=CM-2;a-=i;b-=j;const float*p=HM+(f*(size_t)CM+j)*CM+i;return mix(mix(p[0],p[1],a),mix(p[CM],p[CM+1],a),b)*W_GROW;}
/* ground point: LAND at (x,z); PLANET along direction d. Objects placed here sit on the surface */
static V ground(float x,float z){return v(x,fmaxf(0,hland(x,z)),z);}
static V ground_dir(V d){d=nrm(d);return mul(d,1+fmaxf(0,hsph(d)));}
static inline float gap(V p){if(W_MODE==LAND)return p.y-hland(p.x,p.z);float l=len(p);return l-1-hsph(mul(p,1/l));}
static inline V upat(V p){return W_MODE==LAND?v(0,1,0):nrm(p);}

/* ---------- intersections ---------- */
static inline float isph(V o,V d,V c,float r){V q=sub(o,c);float b=dot(q,d),e=dot(q,q)-r*r,h=b*b-e;if(h<0)return -1;return -b-sqrtf(h);}
static float iobj(const Obj*k,V o,V d,V*n){if(k->k==O_SPH){float t=isph(o,d,k->a,k->ra);if(t>0)*n=mul(sub(add(o,mul(d,t)),k->a),1/k->ra);return t;}
 if(k->k==O_CONE){V ba=sub(k->b,k->a),oa=sub(o,k->a),ob=sub(o,k->b);float ra=k->ra,rb=k->rb,rr=ra-rb,m0=dot(ba,ba),m1=dot(ba,oa),m2=dot(ba,d),m3=dot(d,oa),m5=dot(oa,oa),m6=dot(ob,d),m7=dot(ob,ob),d2=m0-rr*rr,k2=d2-m2*m2,k1=d2*m3-m1*m2+m2*rr*ra,k0=d2*m5-m1*m1+m1*rr*ra*2-m0*ra*ra,h=k1*k1-k0*k2;if(h<0)return -1;
  float t=(-sqrtf(h)-k1)/k2,y=m1-ra*rr+t*m2;if(y>0&&y<d2){*n=nrm(sub(mul(add(oa,mul(d,t)),d2),mul(ba,y)));return t;}
  float h1=m3*m3-m5+ra*ra,h2=m6*m6-m7+rb*rb,r=1e9f;if(h1>0){r=-m3-sqrtf(h1);*n=mul(add(oa,mul(d,r)),1/ra);}if(h2>0){t=-m6-sqrtf(h2);if(t<r){r=t;*n=mul(add(ob,mul(d,t)),1/rb);}}return r>1e8f?-1:r;}
 V q=sub(o,k->a);float O[3]={dot(q,k->ax),dot(q,k->ay),dot(q,k->az)},D[3]={dot(d,k->ax),dot(d,k->ay),dot(d,k->az)},Hh[3]={k->h.x,k->h.y,k->h.z};float t0=-1e9f,t1=1e9f;int ax=0;for(int i=0;i<3;i++){float di=fabsf(D[i])<1e-7f?1e-7f:D[i];float a=(-Hh[i]-O[i])/di,b=(Hh[i]-O[i])/di;if(a>b){float c=a;a=b;b=c;}if(a>t0){t0=a;ax=i;}if(b<t1)t1=b;}if(t0>t1||t0<0)return -1;V A=ax==0?k->ax:ax==1?k->ay:k->az;*n=mul(A,D[ax]>0?-1:1);return t0;}

/* ---------- renderer ---------- */
#define TS 24
#define MT 900
#define SG 128
#define SM 160
static int*tb_,*tn_,*sb_,*sn_,*ab_,*an_,TW,THh;static V La,Lb,L_;static V Cf,Cr,Cu;static float CF,CX,CY,Q_;static _Thread_local int hid;static float T_;static V SC;static float SE;
#define ASG 96
#define ASM 40
static inline int cell(float a,float e,int n){return (int)floorf((a+e)*n/(2*e));}
static float shadow(V so,int self){float sh=1;V r=sub(so,SC);int x=cell(dot(r,La),SE,SG),y=cell(dot(r,Lb),SE,SG);if(x>=0&&y>=0&&x<SG&&y<SG){int k=y*SG+x;for(int j=0;j<sn_[k];j++){int id=sb_[k*SM+j];if(id==self)continue;const Obj*o=&OB[id];if(o->k==O_SPH){V q=sub(o->a,so);float b=dot(q,L_);if(b<=0)continue;float d=sqrtf(fmaxf(0,dot(q,q)-b*b));sh=fminf(sh,ss(o->ra*.7f,o->ra*1.15f,d));}else{V n;if(iobj(o,so,L_,&n)>0)sh=0;}if(sh<=0)return 0;}}
 float st=.012f;for(int k=0;k<18;k++){V p=add(so,mul(L_,st));float g=gap(p);if(W_MODE==LAND?p.y>W_HMAX:len(p)>1+W_HMAX)break;sh=fminf(sh,cl(.5f+7*g/st));if(sh<=0)return 0;st+=fmaxf(.016f*(1+k*.15f),g*.7f);}return sh;}
static V sky(V D){V c=W_MODE==LAND?mx(SKY_LOW,SKY,ss(-.02f,.42f,D.y)):SKY;if(SUN_R>0){float a=dot(D,nrm(sub(SUN_POS,EYE)));a=acosf(a>1?1:a<-1?-1:a);c=mx(c,hex(0xFFE27A),.5f*expf(-a*8));}return c;}
static V trace(float px,float py){V D=nrm(add(Cf,add(mul(Cr,(px-CX)/CF),mul(Cu,-(py-CY)/CF))));V O=EYE;hid=0;float best=1e9f;V N=v(0,1,0),P=O,alb=v(0,0,0);float em=0;int hit=0;
 float tw=-1,s0=0,s1=-1;
 if(W_MODE==LAND){if(W_WATER&&D.y<-1e-5f)tw=-O.y/D.y;float top=W_HMAX*W_GROW+.01f;s0=O.y>top?(D.y<0?(top-O.y)/D.y:1e9f):0;s1=D.y<0?(W_WATER?tw:(O.y+.6f)/-D.y):(D.y>1e-5f?(top-O.y)/D.y:60);if(s1>60)s1=60;}
 else{float a=isph(O,D,v(0,0,0),1+W_HMAX*W_GROW+.01f);if(a>0){tw=isph(O,D,v(0,0,0),1);s0=a;s1=tw>0?tw:a+2*(-dot(O,D)-a);}}
 if(s0<s1){float s=s0,p0=s;int got=0;for(int k=0;k<220&&s<s1;k++){float g=gap(add(O,mul(D,s)));if(g<.0008f*(1+s*.2f)){got=1;break;}p0=s;s+=fmaxf(g*.5f,.0016f*(1+s*.5f));}
  if(got){float lo=p0,hi=s;for(int k=0;k<7;k++){float m=(lo+hi)/2;if(gap(add(O,mul(D,m)))<0)hi=m;else lo=m;}V p=add(O,mul(D,hi));float h=W_MODE==LAND?p.y:len(p)-1;if(h>.002f||!W_WATER){best=hi;hit=1;P=p;float e=.004f*(1+hi*.15f);V u=upat(p);if(W_MODE==LAND)N=nrm(v(hland(p.x-e,p.z)-hland(p.x+e,p.z),2*e,hland(p.x,p.z-e)-hland(p.x,p.z+e)));else{V tx=nrm(crs(v(.12f,1,.07f),u)),ty=crs(u,tx);float a=hsph(nrm(add(u,mul(tx,e)))),b=hsph(nrm(add(u,mul(tx,-e)))),c=hsph(nrm(add(u,mul(ty,e)))),d=hsph(nrm(add(u,mul(ty,-e))));N=nrm(sub(u,add(mul(tx,(a-b)/(2*e)),mul(ty,(c-d)/(2*e)))));}
    alb=scene_color(W_MODE==LAND?p:u,h/fmaxf(W_GROW,1e-3f),1-dot(N,u),T_,&em);hid=1+(int)(alb.x*7)+(int)(alb.y*50)+(int)(alb.z*300);}}}
 if(!hit&&tw>0&&W_WATER){best=tw;hit=2;P=add(O,mul(D,tw));V u=upat(P);float h=W_MODE==LAND?hland(P.x,P.z):hsph(u);alb=mx(SEA_DEEP,SEA_SHALLOW,ss(-.16f,-.005f,h));float fo=ns(v(P.x*9,P.z*9+P.y*9,T_*.6f));if(h>-.012f-.012f*fo+.006f*sinf(T_*2.2f))alb=mx(alb,v(1,1,1),.55f);float f=W_MODE==LAND?11:34;V q=mul(P,f);float at=1/(1+best*.12f);N=nrm(add(u,mul(v(ns(v(q.x,q.y+T_*.9f,q.z))-.5f,0,ns(v(q.x+9,q.y+T_*.9f,q.z+4))-.5f),.10f*at)));hid=900;}
 int tk=((int)(py/TS))*TW+(int)(px/TS);if(tk>=0&&tk<TW*THh)for(int j=0;j<tn_[tk];j++){int i=tb_[tk*MT+j];V n;float t=iobj(&OB[i],O,D,&n);if(t>0&&t<best){best=t;hit=3;P=add(O,mul(D,t));N=n;alb=OB[i].col;em=OB[i].em;hid=1000+i;}}
 if(SUN_R>0){float t=isph(O,D,SUN_POS,SUN_R);if(t>0&&t<best){V n=nrm(sub(add(O,mul(D,t)),SUN_POS));hid=30000;return mx(hex(0xFFB31A),SUN_COL,ss(.05f,.75f,-dot(n,D)));}}
 V bg=sky(D);if(!hit)return v(fminf(bg.x,1),fminf(bg.y,1),fminf(bg.z,1));
 V col;if(em>=1)col=alb;else{V u=upat(P);float nl=dot(N,L_),sh=nl>0&&em<.6f?shadow(add(P,mul(N,.005f)),hid>=1000?hid-1000:-1):1;if(W_MODE==PLANET)sh*=ss(-.12f,.25f,dot(u,L_));float dif=cl(nl)*sh,ao=1;
  if(hit==1){int x=0,y=0;if(W_MODE==LAND){x=cell(P.x,W_EXT,ASG);y=cell(P.z,W_EXT,ASG);}else{x=cell(P.x,2,ASG/3);y=cell(P.y,2,ASG/3)*(ASG/3)+cell(P.z,2,ASG/3);x+=0;}int k=W_MODE==LAND?y*ASG+x:y*(ASG/3)+x;if(k>=0&&k<ASG*ASG*4)for(int j=0;j<an_[k];j++){const Obj*o=&OB[ab_[k*ASM+j]];V q=sub(o->bc,P);float l2=dot(q,q),r=o->k==O_SPH?o->ra:fmaxf(o->ra,fmaxf(o->rb,o->br*.6f));if(l2<9*r*r&&l2>1e-8f){float l=sqrtf(l2);ao*=1-.5f*cl(dot(N,q)/l)*fminf(1,r*r/l2);}}}
  V sk=W_MODE==LAND?mx(SKY,SKY_LOW,.5f):SKY;V amb=mx(mx(hex(0xC98CC8),sk,.35f),mx(hex(0xFFF2F6),sk,.25f),dot(N,u)*.5f+.5f);V lt=add(mul(v(1,.96f,.88f),1.12f*dif),mul(amb,.50f*ao));if(em>0)lt=mx(lt,v(1,1,1),em);col=v(alb.x*lt.x,alb.y*lt.y,alb.z*lt.z);
  float fr=powf(1-cl(-dot(N,D)),3);col=add(col,mul(sk,(hit==2?.42f:.30f)*fr));if(hit==2){V h=nrm(sub(L_,D));col=add(col,mul(v(1,1,1),.6f*powf(cl(dot(N,h)),W_MODE==LAND?160:80)*sh));}}
 if(W_MODE==LAND){float f=best/W_FOG;col=mx(col,bg,1-expf(-f*f));}
 return v(fminf(col.x,1),fminf(col.y,1),fminf(col.z,1));}
static void render(int W,int H,float t,unsigned char*im,V*buf,int*id){Q_=H/1080.f;NO=0;SHADOW=1;SUN_R=0;T_=t;scene_frame(t);if(NO>=MAXO)fprintf(stderr,"warning: object limit reached at t=%.2f\n",t);
 L_=nrm(SUN_DIR);La=nrm(crs(L_,fabsf(L_.y)<.95f?v(0,1,0):v(1,0,0)));Lb=crs(L_,La);Cf=nrm(sub(TGT,EYE));Cr=nrm(crs(Cf,v(0,1,0)));Cu=crs(Cr,Cf);CF=H/2.f/tanf(FOV*PI/360);CX=W/2.f+SHX*Q_*(W/(H*16/9.f));CY=H/2.f+SHY*Q_;
 memset(tn_,0,TW*THh*4);memset(sn_,0,SG*SG*4);memset(an_,0,ASG*ASG*4*4);SC=W_MODE==LAND?TGT:v(0,0,0);SE=W_MODE==LAND?fminf(W_EXT*1.2f,fmaxf(2.5f,len(sub(TGT,EYE)))):2.2f;int over=0;
 for(int i=0;i<NO;i++){Obj*o=&OB[i];V p=sub(o->bc,EYE);float z=dot(p,Cf);if(z+o->br<.05f)continue;int x0,x1,y0,y1;if(z<o->br*1.5f){x0=y0=0;x1=TW-1;y1=THh-1;}else{float X=CX+CF*dot(p,Cr)/z,Y=CY-CF*dot(p,Cu)/z,r=CF*o->br/sqrtf(z*z-o->br*o->br)*1.15f+1.5f;x0=floorf((X-r)/TS);x1=floorf((X+r)/TS);y0=floorf((Y-r)/TS);y1=floorf((Y+r)/TS);if(x0<0)x0=0;if(y0<0)y0=0;if(x1>=TW)x1=TW-1;if(y1>=THh)y1=THh-1;}
  for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){int k=y*TW+x;if(tn_[k]<MT)tb_[k*MT+tn_[k]++]=i;else over=1;}
  if(o->sh&&o->em<.9f){V r=sub(o->bc,SC);float A=dot(r,La),B=dot(r,Lb),R=o->br*1.15f;for(int y=cell(B-R,SE,SG);y<=cell(B+R,SE,SG);y++)for(int x=cell(A-R,SE,SG);x<=cell(A+R,SE,SG);x++)if(x>=0&&y>=0&&x<SG&&y<SG){int k=y*SG+x;if(sn_[k]<SM)sb_[k*SM+sn_[k]++]=i;}
   if(gap(o->bc)<o->br*2.2f){float R3=o->br*2.6f;if(W_MODE==LAND){for(int y=cell(o->bc.z-R3,W_EXT,ASG);y<=cell(o->bc.z+R3,W_EXT,ASG);y++)for(int x=cell(o->bc.x-R3,W_EXT,ASG);x<=cell(o->bc.x+R3,W_EXT,ASG);x++)if(x>=0&&y>=0&&x<ASG&&y<ASG){int k=y*ASG+x;if(an_[k]<ASM)ab_[k*ASM+an_[k]++]=i;}}
    else{int g=ASG/3;for(int a=cell(o->bc.x-R3,2,g);a<=cell(o->bc.x+R3,2,g);a++)for(int b=cell(o->bc.y-R3,2,g);b<=cell(o->bc.y+R3,2,g);b++)for(int c=cell(o->bc.z-R3,2,g);c<=cell(o->bc.z+R3,2,g);c++)if(a>=0&&b>=0&&c>=0&&a<g&&b<g&&c<g){int k=(b*g+c)*g+a;if(an_[k]<ASM)ab_[k*ASM+an_[k]++]=i;}}}}}
 if(over)fprintf(stderr,"warning: too many objects overlap in one spot at t=%.2f; thin the particles\n",t);
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){buf[y*W+x]=trace(x+.5f,y+.5f);id[y*W+x]=hid;}
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){int k=y*W+x;V c=buf[k];int e=0;for(int d=0;d<4&&!e;d++){int X=x+(d==0)-(d==1),Y=y+(d==2)-(d==3);if(X<0||Y<0||X>=W||Y>=H)continue;int j=Y*W+X;if(id[j]!=id[k])e=1;else{V q=sub(buf[j],c);if(dot(q,q)>.012f)e=1;}}
  if(e){static const float F[4][2]={{.13f,.38f},{.62f,.12f},{.88f,.63f},{.37f,.87f}};V s=c;for(int i=0;i<4;i++)s=add(s,trace(x+F[i][0],y+F[i][1]));c=mul(s,.2f);}
  float dn=(hs(x,y,((int)(t*60))&7)-.5f)*.9f;unsigned char*o=im+3*k;float C[3]={c.x,c.y,c.z};for(int i=0;i<3;i++)o[i]=fminf(255,fmaxf(0,powf(cl(C[i]),1/2.2f)*255+.5f+dn));}}
/* usage:  scene still W H time out.ppm   |   scene frames W H fps first last  > rgb24 stream */
static int diorama_main(int c,char**a){if(c<6){fprintf(stderr,"usage: %s still W H t out.ppm | %s frames W H fps f0 f1\n",a[0],a[0]);return 1;}int W=atoi(a[2]),H=atoi(a[3]);SEA_DEEP=hex(0x2B45FF);SEA_SHALLOW=hex(0x5FC7FF);SKY=hex(0xFFA8C5);SKY_LOW=hex(0xFFD9C9);SUN_COL=hex(0xFF5A1C);scene_setup();bake();
 TW=(W+TS-1)/TS;THh=(H+TS-1)/TS;tb_=malloc((size_t)TW*THh*MT*4);tn_=malloc(TW*THh*4);sb_=malloc(SG*SG*SM*4);sn_=malloc(SG*SG*4);ab_=malloc((size_t)ASG*ASG*4*ASM*4);an_=malloc(ASG*ASG*4*4);unsigned char*im=malloc(W*H*3);V*buf=malloc(W*H*sizeof(V));int*id=malloc(W*H*4);
 if(!strcmp(a[1],"still")){render(W,H,atof(a[4]),im,buf,id);FILE*f=fopen(a[5],"wb");if(!f)return 1;fprintf(f,"P6\n%d %d\n255\n",W,H);fwrite(im,1,W*H*3,f);fclose(f);}
 else{float fps=atof(a[4]);for(int f=atoi(a[5]);f<atoi(a[6]);f++){render(W,H,f/fps,im,buf,id);if(fwrite(im,1,W*H*3,stdout)!=(size_t)W*H*3)return 1;}}return 0;}
#endif
