/* Example (LAND mode): "Why do volcanoes erupt?"  10 seconds, three beats. */
#include "diorama.h"
static V C0={1.0f,0,-1.2f};
static float island(float x,float z){V p=v(x*.42f+3.1f,1.7f,z*.42f+8.2f);float r=sqrtf((x-.6f)*(x-.6f)+(z+.7f)*(z+.7f)*1.15f);float n=fbm(p);float h=.62f-r*.215f+(n-.5f)*1.0f;
 float far_=fbm(v(x*.33f+20,4,z*.33f+2))-.60f;return fmaxf(h,far_*2.2f-1.5f*(1-ss(4.6f,6.6f,sqrtf((x-.6f)*(x-.6f)+(z+.7f)*(z+.7f))))-1.5f*ss(-2,1,z));}
static void scene_setup(void){W_MODE=LAND;W_EXT=14;W_HMAX=2.3f;W_FOG=27;}
static float scene_height(V p){float b=island(p.x,p.z),h=b<0?b*.6f:.07f*ss(0,.05f,b)+.16f*ss(.12f,.45f,b)+.05f*fbm(v(p.x*2,0,p.z*2))*ss(.1f,.4f,b);
 float dx=p.x-C0.x,dz=p.z-C0.z,r=sqrtf(dx*dx+dz*dz),a=atan2f(dz,dx);float rr=r*(1+.10f*(ns(v(cosf(a)*2.3f+5,sinf(a)*2.3f+5,r*.6f))-.5f));float q=1-rr/2.15f;if(q>0){float c=1.95f*powf(q,1.75f)*(1+.05f*sinf(a*9+r*2)*ss(.25f,.7f,rr));float rim=1.95f*powf(1-.30f/2.15f,1.75f);if(rr<.30f)c=rim-.40f*ss(.30f,.05f,rr);h+=c;}
 float hx=p.x+3.3f,hz=p.z+2.9f,g=1-sqrtf(hx*hx+hz*hz)/1.4f;if(g>0&&b>0)h+=.62f*powf(g,1.6f)*(.8f+.4f*ns(v(p.x*3,1,p.z*3)));return h;}
static float lava(float x,float z,float t){float dx=x-C0.x,dz=z-C0.z,r=sqrtf(dx*dx+dz*dz),a=atan2f(dz,dx),m=0;static const float A[4]={1.25f,2.05f,.55f,2.85f},S[4]={0,.35f,.6f,.9f};if(r<.27f)return t>2.6f?1:0;for(int i=0;i<4;i++){float d=a-A[i]-.16f*sinf(r*5+i*2)-.05f*sinf(r*11);while(d>PI)d-=2*PI;while(d<-PI)d+=2*PI;float w=.075f+.035f*sinf(r*7+i),front=.27f+(t-6.1f-S[i])*.52f;if(front>1.75f-.15f*i)front=1.75f-.15f*i;if(r<front)m=fmaxf(m,ss(w/r,w/r*.55f,fabsf(d))*ss(front,front-.05f,r));}return m;}
static V scene_color(V p,float h,float sl,float t,float*em){float j=(ns(v(p.x*7,1,p.z*7))-.5f)*.09f;V c=hex(0xFFE3A1);if(h>.055f)c=hex(0x35C27A);if(h+j>.46f)c=hex(0x9C8BEA);if(h+j>1.05f)c=hex(0x5A4A9A);if(h+j>1.36f)c=hex(0x43366F);
 float dx=p.x-C0.x,dz=p.z-C0.z;if(dx*dx+dz*dz<5){float l=lava(p.x,p.z,t);if(l>0){float f=ns(v(p.x*9,p.z*9-t*1.5f,t*.8f));V g=mx(hex(0xFF4A1C),hex(0xFFC42E),ss(.45f,.75f,f)*ss(.5f,1,l));float hot=ss(2.6f,5.5f,t);*em=.95f*l*(h>1.0f&&t<6?hot:1);c=mx(c,g,ss(.1f,.4f,l)*(t<6?hot:1));}}return c;}
static void scene_frame(float t){
 static const CamKey K[]={{0,{-1.5f,2.6f,9.6f},{.6f,.72f,-1},33,300,60},{2.5f,{-.9f,2.35f,8.9f},{.7f,.8f,-1},33,300,60},{5.2f,{.3f,2.2f,5.9f},{1.0f,1.15f,-1.2f},33,340,110},{6.1f,{.35f,2.15f,5.7f},{1.0f,1.2f,-1.2f},33,340,110},{7.6f,{-.3f,2.1f,7.8f},{1.0f,1.62f,-1.2f},35,330,90},{10,{-1.2f,2.2f,8.3f},{1.0f,1.66f,-1.2f},35,330,90}};
 CAMERA(K,t);float boom=ss(6.0f,6.15f,t);shake(3*ss(3.6f,5.9f,t)*(1-boom)+34*boom*expf(-(t-6.1f)*2.2f),t);
 float dusk=ss(3.2f,6.4f,t);SKY=mx(hex(0x7CC9FF),hex(0x5B4B9E),dusk);SKY_LOW=mx(hex(0xFFE9C9),hex(0xFF9A6B),dusk);SUN_DIR=v(-.55f,.62f,.60f);
 V leaf[3]={hex(0x0E8A55),hex(0x18A866),hex(0xFFC42E)};
 for(int i=0;i<2600;i++){float x=(hs(i,1,1)-.5f)*11,z=(hs(i,2,1)-.5f)*10-.6f;float h=hland(x,z);if(h<.09f||h>.40f)continue;float dx=x-C0.x,dz=z-C0.z;if(dx*dx+dz*dz<.9f||fbm(v(x*1.3f,2,z*1.3f))<.50f||(x+3.3f)*(x+3.3f)+(z+2.9f)*(z+2.9f)<.5f||(x>-.6f&&x<1.35f&&z>.5f&&z<1.6f))continue;float s=.085f+.06f*hs(i,3,1);V g=ground(x,z);if(hs(i,4,1)<.55f)pine(g,v(0,1,0),s*1.25f,leaf[i&1]);else tree(g,v(0,1,0),s*1.1f,leaf[hs(i,5,1)<.16f?2:i&1]);}
 /* village */
 for(int i=0;i<7;i++){float x=-.25f+(i%4)*.42f+(i/4)*.2f+.1f*hs(i,7,7),z=.62f+(i/4)*.38f;V g=ground(x,z);if(g.y<.05f)continue;static const unsigned R[3]={0xFF4A1C,0xFFC42E,0x2B45FF};house(g,v(0,1,0),.21f,.25f*(i%3)-.2f,hex(0xFFF6E8),hex(R[i%3]));}
 for(int i=0;i<7;i++){float x=-.6f+i*1.55f+t*.05f,z=-7.5f-2*hs(i,1,3);cloud(v(x,2.7f+.7f*hs(i,2,3),z),v(1,0,0),v(0,1,0),1.5f+hs(i,3,3),mx(v(1,1,1),hex(0xFFC7B0),dusk),1,t,i);}
 V top=v(C0.x,1.72f,C0.z);SHADOW=0;
 /* waking up: thin steam */
 for(int i=0;i<60;i++){float t0=2.4f+i*.065f,u=(t-t0)/1.9f;if(u<=0||u>=1||t0>5.9f)continue;ball(add(top,v(.10f*(hs(i,1,9)-.5f)+.25f*u*u,u*.95f,.1f*(hs(i,2,9)-.5f))),(.035f+.13f*u)*(1-ss(.7f,1,u)),mx(hex(0xFFE1D0),hex(0xBFB2DD),u),.45f);}
 /* ash column */
 SHADOW=1;for(int i=0;i<230;i++){float t0=6.08f+i*.017f,a=(t-t0);if(a<=0)continue;float hgt=2.35f*(1-expf(-a*1.25f)),sp=.10f+.85f*ss(1.0f,2.35f,hgt)+.10f*a;float th=i*2.4f+a*.5f;V c=add(top,v(cosf(th)*sp*sqrtf(hs(i,1,5)),hgt+.16f*hs(i,2,5),sinf(th)*sp*sqrtf(hs(i,1,5))));float r=(.10f+.24f*ss(0,1.4f,a))*(.75f+.5f*hs(i,3,5))*pop(a*5);float lit=expf(-hgt*2.4f);ball(c,r,mx(hex(0x7A6BB5),hex(0xFF7A2E),lit*.9f),.15f+.6f*lit);}
 /* lava bombs */
 SHADOW=0;for(int i=0;i<420;i++){float t0=6.02f+i*.0095f,a=t-t0;if(a<=0||a>2.4f)continue;float th=hs(i,1,6)*2*PI,up=2.1f+1.9f*hs(i,2,6),out=.25f+1.15f*hs(i,3,6);V p0=v(C0.x,1.55f,C0.z);V p=add(p0,v(cosf(th)*out*a,up*a-1.9f*a*a,sinf(th)*out*a));if(p.y<hland(p.x,p.z))continue;float a2=fmaxf(0,a-.07f);V q=add(p0,v(cosf(th)*out*a2,up*a2-1.9f*a2*a2,sinf(th)*out*a2));float r=.022f+.032f*hs(i,4,6);cone(p,q,r,r*.35f,mx(hex(0xFFC42E),hex(0xFF4A1C),cl(a*.9f)),1);}
}
int main(int c,char**a){return diorama_main(c,a);}
