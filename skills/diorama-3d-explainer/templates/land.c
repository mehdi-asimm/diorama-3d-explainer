/* LAND template: an island in a sea that fades into the sky. Copy to <project>/scene.c and change every part marked >>> */
#include "diorama.h"
static void scene_setup(void){W_MODE=LAND;W_EXT=14;W_HMAX=1.8f;W_FOG=27;}

/* >>> terrain: sea level is 0; keep features between 0.05 (beach) and about 1.6 (peaks) */
static float scene_height(V p){
 float r=sqrtf(p.x*p.x+p.z*p.z),n=fbm(v(p.x*.42f+3,1.7f,p.z*.42f+8));
 float b=.60f-r*.20f+(n-.5f)*1.0f;                                   /* the island; b<0 is sea bed */
 b=fmaxf(b,(fbm(v(p.x*.33f+20,4,p.z*.33f+2))-.60f)*2.2f-1.5f*(1-ss(5,7,r))-1.5f*ss(-1,2,p.z)); /* far islands give depth */
 float h=b<0?b*.6f:.07f*ss(0,.05f,b)+.16f*ss(.12f,.45f,b);
 float dx=p.x-.9f,dz=p.z+1.1f,q=1-sqrtf(dx*dx+dz*dz)/1.6f;           /* a mountain */
 if(q>0)h+=1.15f*powf(q,1.5f)*(.8f+.4f*ns(v(p.x*4,1,p.z*4)));
 return h;}

/* >>> ground bands, low to high. Jitter stops the edges looking like contour lines */
static V scene_color(V p,float h,float slope,float t,float*em){
 float j=(ns(v(p.x*7,1,p.z*7))-.5f)*.09f;V c=hex(0xFFE3A1);
 if(h>.055f)c=hex(0x35C27A);if(h+j>.46f)c=hex(0x9C8BEA);if(h+j>.95f)c=v(1,1,1);return c;}

static void scene_frame(float t){
 /* >>> camera: {time, {eye}, {target}, fov, shift right px, shift down px}. shift ~300 leaves the left third for text */
 static const CamKey K[]={{0,{-1.6f,2.3f,8.6f},{.3f,.5f,-.6f},33,300,60},{5,{.6f,1.9f,6.2f},{.6f,.6f,-.8f},33,320,80},{10,{1.6f,2.1f,7.6f},{.4f,.6f,-.7f},33,300,70}};
 CAMERA(K,t);
 /* >>> mood: change the sky at each beat */
 SKY=hex(0x7CC9FF);SKY_LOW=hex(0xFFE9C9);SUN_DIR=v(-.55f,.62f,.60f);
 /* set dressing: scatter by hash so it is the same every frame */
 static const unsigned LEAF[3]={0x0E8A55,0x18A866,0xFFC42E};
 for(int i=0;i<2200;i++){float x=(hs(i,1,1)-.5f)*9,z=(hs(i,2,1)-.5f)*9;float h=hland(x,z);if(h<.09f||h>.40f||fbm(v(x*1.3f,2,z*1.3f))<.50f)continue;float s=.09f+.06f*hs(i,3,1);V g=ground(x,z);if(hs(i,4,1)<.55f)pine(g,v(0,1,0),s*1.25f,hex(LEAF[i&1]));else tree(g,v(0,1,0),s*1.1f,hex(LEAF[hs(i,5,1)<.16f?2:i&1]));}
 for(int i=0;i<6;i++)cloud(v(-.6f+i*1.7f+t*.05f,2.3f+.6f*hs(i,2,3),-7-2*hs(i,1,3)),v(1,0,0),v(0,1,0),1.4f+hs(i,3,3),v(1,1,1),1,t,i);
 /* >>> the story goes here: particles, props and arrows that act out each caption. SHADOW=0 before tiny particles */
}
int main(int c,char**a){return diorama_main(c,a);}
