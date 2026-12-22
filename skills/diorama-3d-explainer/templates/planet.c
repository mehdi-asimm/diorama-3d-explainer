/* PLANET template: a tiny world the camera orbits. Radius is 1, centre is the origin. Copy to <project>/scene.c and change every part marked >>> */
#include "diorama.h"
#define SEALINE .515f
static void scene_setup(void){W_MODE=PLANET;W_HMAX=.42f;}
/* >>> d is a unit direction. Change the offset for different continents */
static float landness(V d){return fbm(add(mul(d,1.55f),v(7.3f,2.1f,4.7f)));}
static float scene_height(V d){float n=landness(d);if(n<SEALINE)return (n-SEALINE)*1.2f;float h=.055f*ss(0,.025f,n-SEALINE)+.06f*ss(.08f,.2f,n-SEALINE);
 float m=ns(add(mul(d,2.4f),v(4,9,2)));h+=.22f*ss(.62f,.9f,m)*ss(.05f,.12f,n-SEALINE)*(.7f+.6f*ns(mul(d,15)));return h;}
static V scene_color(V d,float h,float slope,float t,float*em){float j=(ns(mul(d,24))-.5f)*.03f;V c=h<.052f?hex(0xFFE3A1):hex(0x35C27A);if(h+j>.108f)c=hex(0x9C8BEA);if(h+j>.175f)c=v(1,1,1);return c;}
static void scene_frame(float t){
 /* >>> camera orbits: angle around, height, distance. Distance 5-7 shows the whole world, 2.8-3.2 skims the surface */
 static const float KT[]={0,4,8,10},ANG[]={.2f,1.5f,2.3f,3.1f},UP[]={.45f,.75f,.60f,.40f},DIST[]={7.6f,4.6f,4.6f,8.0f},LOOK[]={0,.45f,.45f,0};
 float a=curve(KT,ANG,4,t),u=curve(KT,UP,4,t),d=curve(KT,DIST,4,t),l=curve(KT,LOOK,4,t);V dir=v(cosf(u)*sinf(a),sinf(u),cosf(u)*cosf(a));
 EYE=mul(dir,d);TGT=v(0,l,0);FOV=28;SHX=330;SHY=20;light_from_camera(.50f,.72f,.62f);
 SKY=hex(0xFFA8C5);                                                     /* >>> flat, bright; change it per beat */
 sun_at(1745,170,d+.5f,95,hex(0xFF5A1C));
 for(int i=0;i<1200;i++){float z=1-2*(i+.5f)/1200,p=i*2.399963f,q=sqrtf(1-z*z);V e=v(q*cosf(p),z,q*sinf(p));float h=hsph(e);if(h<.05f||h>.10f||hs(i,3,9)>.45f)continue;tree(ground_dir(e),e,.045f+.03f*hs(i,2,5),hs(i,8,8)<.2f?hex(0xFFC42E):hex(0x0E8A55));}
 for(int i=0;i<9;i++){float la=(hs(i,5,1)-.5f)*1.8f,lo=i*.7f+hs(i,5,2)*.5f+t*.06f;V e=v(cosf(la)*cosf(lo),sinf(la),cosf(la)*sinf(lo)),r=nrm(crs(v(0,1,0),e));cloud(mul(e,1.36f),r,e,.62f,v(1,1,1),1,t,i);}
 /* >>> the story goes here. Stand things on the ground with ground_dir(d); "up" is d itself */
}
int main(int c,char**a){return diorama_main(c,a);}
