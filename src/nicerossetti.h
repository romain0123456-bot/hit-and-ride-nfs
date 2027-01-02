// Place Rossetti, the square in front of Sainte-Réparate, after photographs of it: pale stone paving, the fountain with its
// obelisk, café terraces and parasols behind their hedges, stone posts, iron lanterns, and the balconies and awnings of the tall
// houses round it. Houses and streets come from IGN; shapes and colours are ours. Included by nicecity.h, inside namespace nicetown.
#pragma once

namespace square {
using mon::Face; using mon::rect; using mon::slab; using mon::STONE; using mon::LAMP; using mon::IRON; using mon::MATT; using mon::WARM; using mon::TAU;
// the terraces: a box no one rides through (the same box stops a bike in nicemap.h)
constexpr float TX0=825.6f,TX1=838.6f,TZ0=-214.4f,TZ1=-196.6f, FX=832.2f,FZ=-205.4f;        // FX,FZ = the fountain

static float ground(const CityGrid& G,float x,float z){ return G.elevation(x,z)+.215f; }
static float3 on(const CityGrid& G,float x,float z,float up=0){ return v3(x,ground(G,x,z)+up,z); }
static Geo& near_(CityGeo& O,float x,float z){ return O.bPlain[size_t(nearBlock(simd_make_float2(x,z)))]; }

// large grey slabs in staggered rows over the square and into the mouths of its streets
static void paving(const CityGrid& G,CityGeo& O){
    const NiceMap& M=*G.real; static const u8x4 TONE[4]={{196,180,156,255},{180,166,146,255},{204,190,166,255},{168,156,140,255}};
    int row=0; for(float z=-222.f;z<-188.f;z+=.8f,row++) for(float x=807.f+(row&1)*.6f;x<850.f;x+=1.2f){
        const float2 c[4]={simd_make_float2(x+.012f,z+.012f),simd_make_float2(x+1.188f,z+.012f),simd_make_float2(x+.012f,z+.788f),simd_make_float2(x+1.188f,z+.788f)};
        bool ok=true; for(float2 k:c) ok&=!M.inHouse(k.x,k.y)&&!M.carriageway(k.x,k.y); if(!ok) continue;
        quad(near_(O,x,z),on(G,c[0].x,c[0].y),on(G,c[1].x,c[1].y),on(G,c[2].x,c[2].y),on(G,c[3].x,c[3].y),TONE[int(h01(int(x*3),row)*3.99f)],{0,150,0,0}); }
}
// the fountain: a round basin, and from it a pale obelisk on its pedestal
static void fountain(const CityGrid& G,CityGeo& O){
    const float3 c=on(G,FX,FZ),up=v3(0,1,0); Geo&P=near_(O,FX,FZ); const u8x4 stone={228,220,204,255},dark={186,176,160,255},water={70,140,160,255};
    lathe(P,c,{simd_make_float2(1.75f,0),simd_make_float2(1.75f,.18f),simd_make_float2(1.55f,.24f),simd_make_float2(1.55f,.72f),simd_make_float2(1.7f,.8f),simd_make_float2(1.35f,.82f),simd_make_float2(1.3f,.62f)},8,[&](int){ return stone; },STONE(13));
    lathe(P,c,{simd_make_float2(1.32f,.66f),simd_make_float2(.02f,.67f)},8,[&](int){ return water; },{90,14,0,0});
    box(P,c+up*1.15f,v3(.95f,1.0f,.95f),0,dark,STONE(16)); box(P,c+up*1.72f,v3(1.15f,.14f,1.15f),0,stone,STONE(20)); box(P,c+up*2.0f,v3(.7f,.45f,.7f),0,stone,STONE(20));
    lathe(P,c+up*2.2f,{simd_make_float2(.34f,0),simd_make_float2(.22f,2.6f),simd_make_float2(.02f,3.0f)},4,[&](int){ return stone; },STONE(30));
    lathe(P,c+up*5.2f,{simd_make_float2(.02f,0),simd_make_float2(.12f,.12f),simd_make_float2(.02f,.24f)},8,[&](int){ return u8x4{214,170,80,255}; },{235,64,10,155});
    for(float a:{0.f,1.5708f,3.1416f,4.7124f}){ const float3 d=v3(cosf(a),0,sinf(a)); tube(P,{c+d*.5f+up*1.3f,c+d*.95f+up*1.25f,c+d*1.15f+up*.7f},.03f,.02f,5,{196,226,240,255},LAMP(20)); }
    O.lamps.push_back({make_float4(c+up*1.4f,9),make_float4(v3(.75f,.85f,1.f)*45,0),make_float4(0,1,0,-1)});
}
static void chair(Geo&g,float3 p,float3 look){                                   // rattan, its back away from the table
    const float yaw=yawOf(along(look)); const float3 t=along(look),up=v3(0,1,0); const u8x4 cane={196,148,92,255},frame={150,104,58,255},mr={0,170,0,0};
    box(g,p+up*.45f,v3(.44f,.05f,.44f),yaw,cane,mr); box(g,p-look*.21f+up*.78f,v3(.42f,.26f,.04f),yaw,cane,mr);
    for(float s:{-.19f,.19f}){ tube(g,{p+t*s+look*.19f,p+t*s+look*.19f+up*.45f},.02f,.02f,4,frame,mr); tube(g,{p+t*s-look*.22f,p+t*s-look*.2f+up*.93f},.022f,.02f,4,frame,mr); }
}
static void table(Geo&g,float3 p,float3 n,int id){
    static const u8x4 SHIRT[5]={{232,228,218,255},{36,56,96,255},{168,52,48,255},{214,158,60,255},{40,42,46,255}};
    const float3 up=v3(0,1,0),t=along(n);
    tube(g,{p,p+up*.72f},.045f,.035f,6,IRON,DM); lathe(g,p+up*.72f,{simd_make_float2(.36f,0),simd_make_float2(.36f,.035f),simd_make_float2(.01f,.04f)},10,[&](int){ return u8x4{184,132,82,255}; },{0,140,0,0});
    for(float s:{-1.f,1.f}){ const float3 q=p+t*(s*.68f),look=-t*s; chair(g,q,look); const int k=int(h01(id,int(s)+5)*97); if(k%5<3) pedestrian(g,q+look*.02f,look,Posture::Sit,SHIRT[k%5]);
        tube(g,{p+t*(s*.16f)+up*.76f,p+t*(s*.16f)+up*.9f},.03f,.04f,6,u8x4{222,232,236,255},{0,40,0,0}); }
}
// a square parasol: a low pyramid of cloth with a scalloped edge, on a pole
static void parasol(CityGeo&O,const CityGrid&G,float x,float z,float half,u8x4 cloth,bool lit){
    Geo&g=O.bPlain[size_t(nearBlock(simd_make_float2(x,z)))]; const float3 p=on(G,x,z),up=v3(0,1,0),top=p+up*3.05f; const u8x4 under={uint8_t(cloth.x*4/5),uint8_t(cloth.y*4/5),uint8_t(cloth.z*4/5),255};
    tube(g,{p,p+up*3.0f},.04f,.035f,6,u8x4{190,188,182,255},{120,90,0,0});
    const float3 c[4]={p+v3(-half,2.45f,-half),p+v3(half,2.45f,-half),p+v3(half,2.45f,half),p+v3(-half,2.45f,half)};
    for(int i=0;i<4;i++){ const float3 a=c[i],b=c[(i+1)%4]; quad(g,a,b,top,top,cloth,{0,200,0,0}); quad(g,b,a,top-up*.06f,top-up*.06f,under,{0,200,0,0}); quad(g,a,b,a-up*.2f,b-up*.2f,cloth,{0,200,0,0}); quad(g,b,a,b-up*.2f,a-up*.2f,under,{0,200,0,0}); }
    if(lit){ box(g,p+up*2.38f,v3(.16f,.1f,.16f),0,WARM,LAMP(60)); O.lamps.push_back({make_float4(p+up*2.2f,7),make_float4(v3(1.f,.66f,.34f)*34,0),make_float4(0,-1,0,-1)}); }
}
// a dark planter with a clipped hedge, from a to b
static void hedge(CityGeo&O,const CityGrid&G,float2 a,float2 b,int seed){
    const float2 d=b-a; const float len=simd_length(d); const float2 t=d/len; const float yaw=yawOf(v3(t.x,0,t.y));
    for(float s=0;s+1.4f<=len+.1f;s+=1.75f){ const float2 m=a+t*(s+.7f); Geo&g=near_(O,m.x,m.y); const float3 p=on(G,m.x,m.y);
        box(g,p+v3(0,.24f,0),v3(1.4f,.48f,.42f),yaw,{58,60,64,255},{60,120,0,0});
        for(int k=0;k<4;k++){ const float2 q=m+t*(-.48f+k*.32f); blob(g,on(G,q.x,q.y,.70f+.05f*h01(seed+k,int(s*3))),.25f,.27f,7,4,{66,112,52,255},seed*7+k+int(s*11)); } }
}
static void bollard(CityGeo&O,const CityGrid&G,float x,float z){
    lathe(near_(O,x,z),on(G,x,z),{simd_make_float2(.19f,0),simd_make_float2(.17f,.72f),simd_make_float2(.2f,.78f),simd_make_float2(.14f,.92f),simd_make_float2(.01f,.97f)},10,[&](int){ return u8x4{210,198,174,255}; },{0,200,0,0});
}
static void terraces(const CityGrid& G,CityGeo& O){
    int id=0;
    for(int j=0;j<7;j++) for(int i=0;i<5;i++,id++){ const float x=827.0f+i*2.55f+(j&1)*.25f,z=-213.1f+j*2.55f; if(hypotf(x-FX,z-FZ)<3.0f) continue;
        table(near_(O,x,z),on(G,x,z),(i+j)&1?v3(0,0,1):v3(1,0,0),id*13+7); }
    const u8x4 white={246,243,234,255},red={178,36,42,255};
    for(float z:{-211.6f,-199.4f}) for(float x:{828.6f,835.6f}) parasol(O,G,x,z,1.75f,white,true);
    parasol(O,G,836.6f,-205.4f,1.6f,red,true); parasol(O,G,827.9f,-205.5f,1.5f,white,false);
    hedge(O,G,simd_make_float2(TX0,TZ0+.2f),simd_make_float2(TX0,-206.4f),3); hedge(O,G,simd_make_float2(TX0,-203.9f),simd_make_float2(TX0,TZ1),11);
    hedge(O,G,simd_make_float2(TX0+.4f,TZ1),simd_make_float2(TX1,TZ1),19); hedge(O,G,simd_make_float2(TX1,TZ0+.2f),simd_make_float2(TX1,TZ1-.4f),29);
    for(float z=-213.4f;z<-195.f;z+=2.75f) bollard(O,G,824.2f,z);
}
// a black iron lantern on a bracket, out from a wall
static void lantern(CityGeo&O,Geo&g,const Face&f,float u,float y){
    const float3 foot=f.P(u,y,0),head=f.P(u,y+.05f,.62f); tube(g,{foot+v3(0,-.35f,0),foot+v3(0,.28f,0),head+v3(0,.28f,0)},.025f,.02f,4,IRON,DM);
    box(g,head,v3(.26f,.38f,.26f),f.yaw(),WARM,LAMP(85)); box(g,head+v3(0,.24f,0),v3(.34f,.08f,.34f),f.yaw(),IRON,DM); box(g,head-v3(0,.23f,0),v3(.18f,.07f,.18f),f.yaw(),IRON,DM);
    O.lamps.push_back({make_float4(f.P(u,y-.1f,1.0f),11),make_float4(v3(1.f,.64f,.30f)*52,0),make_float4(0,-1,0,-1)});
}
static void people(const CityGrid& G,CityGeo& O){
    static const float3 SHIRT[7]={v3(.72f,.70f,.66f),v3(.10f,.22f,.44f),v3(.62f,.10f,.10f),v3(.78f,.56f,.16f),v3(.12f,.36f,.30f),v3(.70f,.34f,.42f),v3(.06f,.06f,.07f)};
    // strolling along the north and south sides, clear of the way the riders come in
    struct W{ float x,z,wx,wz; }; static const W AT[]={{830,-190.4f,1,0},{838,-191.8f,1,0},{845,-194.5f,.1f,-1},{842.2f,-201.5f,0,1},{841.4f,-212,0,1},{833,-194.8f,1,0}};
    int k=0; for(const auto&w:AT){ const float2 d=simd_normalize(simd_make_float2(w.wx,w.wz)); for(int j=0;j<2;j++) O.walkers.push_back({on(G,w.x+j*.55f*d.y,w.z-j*.55f*d.x,-.19f),v3(d.x,0,d.y),SHIRT[(k*3+j*2)%7],1.0f+.4f*h01(k,3),Stroll::lap*h01(k,7),(k+j)%Stroll::styles}); k++; }
    // standing before the front of the cathedral and the war memorial, looking up
    static const float S[][3]={{812.0f,-196.2f,0},{813.0f,-197.6f,1},{810.9f,-201.4f,2}};
    for(const auto&s:S){ const float3 p=on(G,s[0],s[1]); const u8x4 c=pack(SHIRT[int(s[2])+1],255); pedestrian(near_(O,s[0],s[1]),p,normalize(v3(-1,0,.15f*(s[2]-1))),Posture::Stand,c); }
}
}
// the balconies, awnings and lanterns of one wall of a house round the square: r from rossettiHouse (1 = the red house)
static void rossettiDress(CityGeo&O,Geo&P,float3 a,float3 b,float base,float top,const Spec&s,int bays,int r,bool bare){
    using namespace square; const Face f(simd_make_float2(a.x,a.z),simd_make_float2(b.x,b.z),base); if(f.len<3.f) return;
    const float bay=f.len/std::max(1,bays); const u8x4 stone={232,222,200,255},iron={32,34,38,255},pot={176,92,58,255},leaf={72,116,52,255},bloom={206,52,60,255};
    auto balcony=[&](float u0,float u1,float y,int seed){
        slab(P,f,u0,u1,y-.1f,y,.6f,stone,STONE(12),0); for(float u:{u0+.18f,u1-.18f}) slab(P,f,u-.07f,u+.07f,y-.4f,y-.1f,.34f,stone,STONE(8),0);
        slab(P,f,u0,u1,y+.94f,y+1.0f,.06f,iron,MATT,.55f); slab(P,f,u0,u1,y+.12f,y+.16f,.04f,iron,MATT,.56f);
        for(float u=u0+.04f;u<u1;u+=.15f) rect(P,f,u-.014f,u+.014f,y,y+.96f,.58f,iron,MATT);
        for(float u:{u0+.02f,u1-.02f}){ const float3 q=f.P(u,y+.94f,.56f),w=f.P(u,y+.94f,0); tube(P,{w,q},.025f,.025f,4,iron,MATT); }
        if(h01(seed,21)<.45f){ const float u=lerpf(u0+.3f,u1-.3f,h01(seed,22)); box(P,f.P(u,y+.14f,.36f),v3(.46f,.24f,.22f),f.yaw(),pot,MATT); for(int k=0;k<3;k++) blob(P,f.P(u-.15f+k*.15f,y+.34f,.36f),.12f,.13f,6,3,k==1&&h01(seed,23)<.6f?bloom:leaf,seed+k); } };
    for(int fl=0;fl<s.nf;fl++){ const float y=s.gh+(fl+s.sill)*s.fh-.04f; if(base+y+s.fh*s.wh>top-.2f) break;
        if(r!=1&&fl==1&&(r==4||r==6)){ balcony(.25f,f.len-.25f,y,fl*31+r); continue; }                                   // one long balcony on the noble floor
        for(int i=0;i<bays;i++){ if(r==1?(i+fl)%2!=0&&fl!=1:(i*2+fl+r)%3!=0) continue; const float u=(i+.5f)*bay,half=std::min(bay*.5f-.06f,bay*s.ww*.5f+.36f); balcony(u-half,u+half,y,fl*31+i*7+r); } }
    if(bare) for(int fl=0;fl<s.nf;fl++){ const float y=s.gh+(fl+s.sill)*s.fh,high=s.fh*s.wh,win=bay*s.ww; if(base+y+high>top-.3f) break;          // green shutters, where the street code draws none
        static const u8x4 GREEN[2]={{69,115,93,255},{97,132,126,255}}; const float width=std::min(.55f,(bay-win)*.45f);
        for(int i=0;i<bays;i++) for(float k:{-1.f,1.f}){ const float u=(i+.5f)*bay+k*(win*.5f+.03f),v=u+k*width; rect(P,f,std::min(u,v),std::max(u,v),y,y+high,.05f,GREEN[r==2||r==5],{0,196,0,0}); } }
    // the awning over the ground floor
    static const u8x4 AWN[7]={{234,182,54,255},{240,234,220,255},{230,176,60,255},{172,34,40,255},{172,34,40,255},{240,236,224,255},{166,40,36,255}};
    const u8x4 cloth=AWN[r-1],fold={uint8_t(cloth.x*5/6),uint8_t(cloth.y*5/6),uint8_t(cloth.z*5/6),255};
    const float y1=std::min(3.15f,s.gh-.35f); const int m=std::max(2,int((f.len-.8f)/.7f)); const float wide=(f.len-.8f)/m;
    for(int k=0;k<m;k++){ const float u=.4f+wide*k; const float3 A=f.P(u,y1,.1f),B=f.P(u+wide,y1,.1f),C=f.P(u,y1-.55f,1.45f),D=f.P(u+wide,y1-.55f,1.45f),hang=v3(0,-.22f,0); const u8x4 c=k&1?cloth:fold;
        quad(P,A,B,C,D,c,{0,200,0,0}); quad(P,B,A,D,C,c,{0,200,0,0}); quad(P,C,D,C+hang,D+hang,c,{0,200,0,0}); quad(P,D,C,D+hang,C+hang,c,{0,200,0,0}); }
    for(float u=1.1f;u<f.len-.6f;u+=7.5f) lantern(O,P,f,u,y1+.75f);
    if(r==2&&f.len>6){ const float u=f.len*.72f,y=y1+1.0f; for(int k=0;k<16;k++){ const float a0=TAU*k/16,a1=TAU*(k+1)/16; auto at=[&](float q,float rr,float d){ return f.P(u+cosf(q)*rr,y+sinf(q)*rr,d); }; mon::tri(P,f.P(u,y,.16f),at(a0,.36f,.16f),at(a1,.36f,.16f),{250,244,228,255},mon::GLOW(30)); quad(P,at(a0,.36f,.18f),at(a1,.36f,.18f),at(a0,.45f,.18f),at(a1,.45f,.18f),iron,MATT); }
        rect(P,f,u-.018f,u+.018f,y,y+.28f,.2f,iron,MATT); rect(P,f,u,u+.2f,y-.015f,y+.015f,.2f,iron,MATT); }
}
static void rossettiSquare(const CityGrid& G,CityGeo& O){
    square::paving(G,O); square::fountain(G,O); square::terraces(G,O); square::people(G,O);
}
