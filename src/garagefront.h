// The front of a garage in the real town: a wide lit door with a view inside, neon signs in tube letters, a sign that
// juts out over the pavement and coloured floodlights. Included by nicecity.h, whose quad, box and tube it uses.
#pragma once
#include "garagespot.h"
#include "career.h"

namespace nicetown {
// is there a garage on this wall (its own front covers everything there)
static bool garageAt(float2 mid){ for(const auto& g:garageFronts()){ const float2 d=mid-g.door; if(std::fabs(simd_dot(d,g.n))<.6f&&std::fabs(simd_dot(d,g.t))<g.width*.5f+5) return true; } return false; }

// capital letters as glowing tubes, on a grid 4 wide and 6 high: pairs of points, -1 ends a stroke
static const char* glyph(char c){
    switch(c){
        case 'A': return "00 04 26 44 40;02 42"; case 'B': return "00 06 36 45 44 33 03;33 42 41 30 00"; case 'E': return "46 06 00 40;03 33"; case 'G': return "45 36 16 05 01 10 30 41 43 23";
        case 'I': return "00 06"; case 'M': return "00 06 23 46 40"; case 'N': return "00 06 40 46"; case 'O': return "10 01 05 16 36 45 41 30 10"; case 'R': return "00 06 36 45 44 33 03;23 40";
        case 'S': return "45 36 16 05 04 13 33 42 41 30 10 01"; case 'T': return "06 46;26 20"; case 'U': return "06 01 10 30 41 46"; case 'V': return "06 20 46"; case 'Y': return "06 23 46;23 20";
        case 'Z': return "06 46 00 40"; case '-': return "03 33"; case 'C': return "45 36 16 05 01 10 30 41"; default: return "";
    }
}
static float advance(char c){ return c=='I'?2.f:c==' '?3.f:c=='-'?5.f:5.6f; }
static float textUnits(const char* s){ float w=0; for(;*s;s++) w+=advance(*s); return w-1.6f; }
// writes s centred on `mid`; x = the way one reads, up = up
static void neonText(Geo&g,const char* s,float3 mid,float3 x,float3 up,float high,float wide,float r,u8x4 col,u8x4 mr){
    const float unit=std::min(high/6,wide/textUnits(s)); float at=-textUnits(s)*unit*.5f;
    for(;*s;s++){
        const char* p=glyph(*s); bool have=false; float3 last=mid;
        while(*p){
            if(*p==';'){ have=false; p++; continue; } if(*p==' '){ p++; continue; }
            const float3 q=mid+x*(at+float(p[0]-'0')*unit)+up*((float(p[1]-'0')-3)*unit); p+=2;
            if(have) tube(g,{last,q},r,r,5,col,mr); last=q; have=true;
        }
        at+=advance(*s)*unit;
    }
}
static void garageFront(const GarageFront&F,CityGeo&O){
    Geo&g=O.bPlain[size_t(farBlock(F.door))];          // in the far blocks: the signs show from the end of the street
    const float3 t=v3(F.t.x,0,F.t.y), n=v3(F.n.x,0,F.n.y), up=v3(0,1,0), c=v3(F.door.x,F.base,F.door.y);
    const float W=F.width, H=F.height, yaw=atan2f(n.x,n.z), dw=std::min(4.6f,W*.52f), dh=std::min(3.35f,H-2.1f), Z=.62f;
    auto at=[&](float x,float y,float z){ return c+t*x+up*y+n*z; };
    // a flat rectangle on the front, x0..x1 along the wall, y0..y1 up, z out of the wall
    auto flat=[&](float x0,float x1,float y0,float y1,float z,u8x4 col,u8x4 mr){ quad(g,at(x1,y0,z),at(x0,y0,z),at(x1,y1,z),at(x0,y1,z),col,mr); };
    const u8x4 dark={30,32,42,255}, steel={96,100,110,255}, black={10,11,16,255}, paint={0,150,0,0}, metal={190,90,0,0};
    auto glow=[&](int z){ return u8x4{0,110,uint8_t(z),255}; };
    const u8x4 pink={255,36,160,255}, cyan={40,226,255,255}, orange={255,140,24,255}, white={235,244,255,255}, violet={168,60,255,255};
    // the slab the front is made of, its door cut out
    const float side=(W-dw)*.5f;
    for(float sd:{-1.f,1.f}) box(g,at(sd*(dw+side)*.5f,(H-1.f)*.5f,Z*.5f),v3(side,H+1.f,Z),yaw,dark,paint);
    box(g,at(0,(H+dh)*.5f,Z*.5f),v3(dw,H-dh,Z),yaw,dark,paint);
    // what one sees through the door: a lit workshop, drawn in perspective on a flat wall
    const float bx=dw*.33f, by=.72f, bt=dh-.86f, top=dh-.5f;
    auto piece=[&](float x0,float y0,float x1,float y1,float x2,float y2,float x3,float y3,float z,u8x4 col,u8x4 mr){ quad(g,at(x0,y0,z),at(x1,y1,z),at(x2,y2,z),at(x3,y3,z),col,mr); };          // bottom right, bottom left, top right, top left
    piece(dw*.5f,0,-dw*.5f,0,bx,by,-bx,by,.10f,{150,128,116,255},glow(7));          // floor
    piece(-bx,by,-dw*.5f,0,-bx,bt,-dw*.5f,top,.10f,{96,80,128,255},glow(5)); piece(dw*.5f,0,bx,by,dw*.5f,top,bx,bt,.10f,{76,92,140,255},glow(5));          // side walls
    piece(bx,bt,-bx,bt,dw*.5f,top,-dw*.5f,top,.10f,{56,48,70,255},glow(2));          // ceiling
    flat(-dw*.5f,dw*.5f,top,dh,.10f,{30,26,38,255},paint);
    flat(-bx,bx,by,bt,.10f,{160,104,176,255},glow(10));          // back wall
    for(float x:{-dw*.5f,dw*.5f}) for(float y:{0.f,top}) tube(g,{at(x,y,.12f),at(x<0?-bx:bx,y<1?by:bt,.12f)},.018f,.018f,5,violet,glow(10));          // the corners of the room
    for(int i=1;i<=3;i++){ const float k=i/4.f, x=dw*.5f+(bx-dw*.5f)*k, y=by*k; tube(g,{at(-x,y,.12f),at(x,y,.12f)},.008f,.008f,4,steel,metal); }
    for(int i=0;i<2;i++){ const float x=(i?1:-1)*dw*.17f; flat(x-.22f,x+.22f,top-.17f,top-.07f,.14f,white,glow(44)); }          // lamps under the ceiling
    flat(-bx*.78f,bx*.78f,bt-.24f,bt-.06f,.13f,black,paint); neonText(g,"RIVIERA",at(0,bt-.15f,.16f),t,up,.15f,bx*1.4f,.010f,pink,glow(40));
    flat(-bx*.92f,-bx*.40f,by,by+.66f,.14f,{206,32,32,255},glow(1)); for(int i=0;i<3;i++) flat(-bx*.88f,-bx*.44f,by+.16f+i*.17f,by+.18f+i*.17f,.15f,white,glow(3));          // the red tool chest
    flat(bx*.30f,bx*.96f,by+.34f,by+.39f,.14f,steel,metal); flat(bx*.30f,bx*.96f,by+.80f,by+.85f,.14f,steel,metal);          // a rack of wheels
    auto ring=[&](float x,float y,float z,float r,float thick,u8x4 col,u8x4 mr){ std::vector<float3> p; for(int i=0;i<=18;i++){ const float a=6.2831853f*i/18; p.push_back(at(x+cosf(a)*r,y+sinf(a)*r,z)); } tube(g,p,thick,thick,6,col,mr); };
    for(int i=0;i<3;i++){ const float x=bx*(.42f+.22f*i); ring(x,by+.57f,.16f,.14f,.052f,black,paint); ring(x,by+.57f,.18f,.075f,.014f,i==1?u8x4{230,46,40,255}:u8x4{224,196,96,255},glow(5)); ring(x,by+.17f,.16f,.14f,.052f,black,paint); }
    // a bike on the lift in the middle
    flat(-dw*.27f,dw*.27f,.30f,.37f,.20f,steel,metal); flat(-dw*.24f,dw*.24f,.22f,.28f,.22f,cyan,glow(30)); flat(-dw*.06f,dw*.06f,.04f,.30f,.19f,dark,paint);
    { const float r=.22f, y=.37f+r; ring(-r*1.75f,y,.26f,r,.06f,black,paint); ring(r*1.75f,y,.26f,r,.06f,black,paint); ring(-r*1.75f,y,.28f,r*.45f,.016f,steel,metal); ring(r*1.75f,y,.28f,r*.45f,.016f,steel,metal);
      piece(r*1.0f,y+r*.05f,-r*.6f,y+r*.05f,r*1.35f,y+r*1.05f,-r*.9f,y+r*.9f,.30f,{44,46,54,255},metal);
      piece(r*.9f,y+r*1.0f,-r*.4f,y+r*.9f,r*.6f,y+r*1.65f,-r*.1f,y+r*1.5f,.31f,{255,122,20,255},glow(6)); piece(-r*.5f,y+r*.8f,-r*2.2f,y+r*1.5f,-r*.4f,y+r*1.15f,-r*2.4f,y+r*1.75f,.31f,{255,122,20,255},glow(6));
      tube(g,{at(r*1.75f,y,.33f),at(r*1.05f,y+r*1.75f,.33f),at(r*.75f,y+r*1.95f,.33f)},.022f,.022f,6,steel,metal); tube(g,{at(-r*2.2f,y+r*.3f,.33f),at(-r*.4f,y-r*.15f,.33f),at(r*.5f,y+r*.05f,.33f)},.032f,.032f,6,steel,metal); }
    // the roller door, rolled half a metre down, and its box
    for(int i=0;i<4;i++) flat(-dw*.5f,dw*.5f,dh-.14f*(i+1),dh-.14f*i-.02f,.52f,i&1?u8x4{128,132,140,255}:u8x4{98,102,112,255},metal);
    box(g,at(0,dh+.15f,Z+.07f),v3(dw+.3f,.32f,.22f),yaw,steel,metal);
    // neon round the door and down the pillars
    for(float sd:{-1.f,1.f}){
        tube(g,{at(sd*(dw*.5f+.09f),.15f,Z+.05f),at(sd*(dw*.5f+.09f),dh+.02f,Z+.05f)},.045f,.045f,6,pink,glow(34));
        const float px=sd*std::min(dw*.5f+.62f,W*.5f-.22f); tube(g,{at(px,.35f,Z+.05f),at(px,dh+.25f,Z+.05f)},.035f,.035f,6,sd<0?cyan:violet,glow(34));
        tube(g,{at(sd*(W*.5f-.07f),.1f,Z+.05f),at(sd*(W*.5f-.07f),H-.08f,Z+.05f)},.04f,.04f,6,sd<0?violet:cyan,glow(30));
    }
    for(float x=-dw*.5f-.5f;x<dw*.5f+.3f;x+=.4f) flat(x,x+.2f,.02f,.24f,Z+.01f,{246,196,20,255},paint);
    // the big sign: RIVIERA / MOTO TUNING - AZURA BAY
    const float s0=dh+.48f, s1=H-.22f, sw=std::min(W-.7f,8.2f), sh=s1-s0;
    flat(-sw*.5f,sw*.5f,s0,s1,Z+.02f,black,paint);
    tube(g,{at(-sw*.5f,s0,Z+.07f),at(sw*.5f,s0,Z+.07f),at(sw*.5f,s1,Z+.07f),at(-sw*.5f,s1,Z+.07f),at(-sw*.5f,s0,Z+.07f)},.045f,.045f,6,cyan,glow(32));
    neonText(g,"RIVIERA",at(0,s0+sh*.66f,Z+.09f),t,up,sh*.50f,sw*.88f,std::min(.06f,sh*.03f),pink,glow(40));
    neonText(g,"MOTO TUNING - AZURA BAY",at(0,s0+sh*.21f,Z+.09f),t,up,sh*.22f,sw*.92f,std::min(.030f,sh*.014f),white,glow(30));
    // along the top edge
    tube(g,{at(-W*.5f,H+.06f,Z),at(W*.5f,H+.06f,Z)},.07f,.07f,8,pink,glow(36));
    box(g,at(0,H+.02f,Z*.5f),v3(W+.1f,.08f,Z+.1f),yaw,steel,metal);
    // on the wings, if there are any: a motorbike in orange tubes, and the letters NOS
    if(side>2.2f){
        const float x=-(dw*.5f+side*.60f), r=std::min(.34f,side*.135f), y=1.7f, z=Z+.08f;
        flat(x-r*3.2f,x+r*3.2f,y-r*1.6f,y+r*2.7f,Z+.02f,black,paint);
        auto line=[&](std::initializer_list<float> xy,float thick){ std::vector<float3> p; for(auto i=xy.begin();i!=xy.end();i+=2) p.push_back(at(x+i[0]*r,y+i[1]*r,z)); tube(g,p,thick,thick,6,orange,glow(34)); };
        ring(x-r*1.75f,y,z,r,.045f,orange,glow(34)); ring(x+r*1.75f,y,z,r,.045f,orange,glow(34));          // a sports bike in orange tubes
        line({-2.7f,1.65f,-1.5f,1.25f,-.5f,1.1f,.1f,1.75f,.85f,1.75f,1.9f,1.35f,2.2f,.95f,1.35f,.85f,.75f,.05f,-.35f,.05f,-.8f,.75f,-2.7f,1.65f},.028f);
        line({1.75f,0,1.15f,1.6f},.028f); line({-1.75f,0,-.35f,.05f},.028f); line({.85f,1.75f,1.25f,2.3f,1.9f,1.35f},.022f); line({-.5f,.4f,-2.6f,.75f},.040f);
        const float x2=dw*.5f+side*.62f, ws=std::min(side*.7f,2.2f);
        flat(x2-ws*.6f,x2+ws*.6f,1.35f,2.45f,Z+.02f,black,paint);
        neonText(g,"NOS",at(x2,1.9f,Z+.08f),t,up,.72f,ws,.032f,cyan,glow(36));
    }
    // the sign that juts out over the pavement, read along the street
    {
        const float x=-W*.5f+.22f, y0=2.75f, y1=H+1.5f, z=Z+.62f;
        box(g,at(x,(y0+y1)*.5f,z),v3(1.f,y1-y0,.14f),atan2f(t.x,t.z),black,paint);
        for(float sd:{-1.f,1.f}){
            const float3 face=t*sd*.09f, reads=n*(-sd);          // seen from that side, one reads towards the wall or away from it
            const char* word="MOTO"; const float step=(y1-y0-.3f)/4;
            for(int i=0;i<4;i++){ const char one[2]={word[i],0}; neonText(g,one,at(x,y1-.15f-step*(i+.5f),z)+face,reads,up,step*.72f,.62f,.036f,i&1?cyan:pink,glow(40)); }
            tube(g,{at(x,y0+.05f,z-.48f)+face,at(x,y1-.05f,z-.48f)+face,at(x,y1-.05f,z+.48f)+face,at(x,y0+.05f,z+.48f)+face,at(x,y0+.05f,z-.48f)+face},.03f,.03f,6,orange,glow(32));
        }
        box(g,at(x,H+1.62f,z),v3(.5f,.14f,.5f),yaw,steel,metal); box(g,at(x,H+1.78f,z),v3(.16f,.16f,.16f),yaw,pink,glow(60));
    }
    // arrows painted on the pavement up to the door
    for(int i=0;i<3;i++){ const float z=Z+.5f+i*.62f; for(float sd:{-1.f,1.f}) quad(g,at(0,.015f,z),at(sd*.62f,.015f,z+.34f),at(0,.015f,z+.20f),at(sd*.62f,.015f,z+.54f),{250,200,24,255},glow(3)); }
    auto lamp=[&](float x,float y,float z,float reach,float3 col){ O.lamps.push_back({make_float4(at(x,y,z),reach),make_float4(col,0),make_float4(0,-1,0,-1)}); };
    lamp(0,dh-.2f,Z+1.1f,15,v3(1.f,.80f,.62f)*260); lamp(0,H-.3f,Z+1.6f,13,v3(1.f,.16f,.62f)*210);
    lamp(-W*.5f+.8f,2.6f,Z+1.4f,12,v3(.16f,.76f,1.f)*200); lamp(W*.5f-.8f,2.6f,Z+1.4f,12,v3(.62f,.22f,1.f)*200);
}
static void garages(const CityGrid& G,CityGeo&O){ (void)G; for(const auto& f:garageFronts()) garageFront(f,O); }
}
