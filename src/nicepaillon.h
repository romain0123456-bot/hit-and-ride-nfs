// The Coulee verte (Promenade du Paillon) and the I (heart) AZURA BAY letters on the quay under the Chateau.
// Places are ours, set by hand between the streets IGN measured. Included by nicecity.h, inside namespace nicetown.
// The water jets and the lit letters use surface 157: plain by day, glowing after dusk; uv = (height that rises and falls, phase).
#pragma once

namespace green {
using mon::Face;
static u8x4 NEON(int power,int rough=40){ return {0,uint8_t(rough),uint8_t(power),157}; }
static const u8x4 PALE={214,204,184,255},EDGE={170,158,138,255},SOFT={92,124,134,255},SAND={196,170,128,255},WOOD={168,112,62,255},WOOD2={138,90,50,255},WOODL={196,146,92,255},STEELARC={58,38,30,255},POST={58,64,62,255};
static const u8x4 M0={0,214,0,0},WET={70,16,0,0},WOODMR={0,176,0,0};

// the terrain is drawn a step above the measured ground (landOffset), and nearly flush beside the paved ways
static float3 onGround(const CityGrid&G,float x,float z,float up){ return v3(x,G.elevation(x,z)+std::max(G.landOffset(x,z),.15f)+up,z); }
static bool open_(const CityGrid&G,float x,float z,float r){ return G.real->clear(x,z,r)&&!G.real->inHouse(x,z); }

// the winding paths, through the middle of the garden
static const std::vector<std::vector<float2>>& paths(){
    static const auto f=[](float x,float z){ return simd_make_float2(x,z); };
    static const std::vector<std::vector<float2>> P={
        {f(424,-194),f(440,-180),f(461,-173),f(486,-178),f(506,-171),f(521,-158),f(534,-142),f(547,-139)},
        {f(568,-140),f(590,-123),f(615,-124),f(642,-107),f(664,-103),f(686,-90)},
        {f(712,-66),f(732,-56),f(752,-45),f(770,-40),f(790,-31),f(808,-17),f(826,-6),f(843,9),f(859,26),f(874,42)} };
    return P;
}
// the same, as points a metre apart
static const std::vector<std::vector<float2>>& smoothPaths(){
    static const std::vector<std::vector<float2>> S=[]{ std::vector<std::vector<float2>> out;
        for(const auto&w:paths()){ std::vector<float2> p; const int n=int(w.size());
            for(int i=0;i+1<n;i++){ const float2 a=w[size_t(std::max(0,i-1))],b=w[size_t(i)],c=w[size_t(i+1)],d=w[size_t(std::min(n-1,i+2))]; const int m=std::max(1,int(simd_distance(b,c)));
                for(int k=0;k<m;k++){ const float t=float(k)/m; p.push_back((b*2+(c-a)*t+(a*2-b*5+c*4-d)*(t*t)+(b*3-a-c*3+d)*(t*t*t))*.5f); } }
            p.push_back(w.back()); out.push_back(std::move(p)); }
        return out; }();
    return S;
}
// the mirror of water beside Place Massena
static const float2 MIRROR=simd_make_float2(387.5f,-203.7f),MU=simd_make_float2(.933f,.360f),MV=simd_make_float2(-.360f,.933f); static const float MHL=34,MHW=11;
static float2 mirrorAt(float u,float v){ return MIRROR+MU*u+MV*v; }
// the wooden sea creatures: where, which way, how far round each nothing else may stand
static const float2 WHALE_A=simd_make_float2(771.f,-57.5f),WHALE_B=simd_make_float2(797.f,-43.f),TURTLE=simd_make_float2(755.f,-70.f),DOLPHIN1=simd_make_float2(806.f,-29.f),DOLPHIN2=simd_make_float2(815.f,-35.f),MANTA=simd_make_float2(748.f,-57.f);
static const float2 ARC_A=simd_make_float2(277.6f,-278.6f),ARC_B=simd_make_float2(322.4f,-261.4f);
static float toSegment(float2 p,float2 a,float2 b){ const float2 e=b-a; const float u=std::clamp(simd_dot(p-a,e)/simd_dot(e,e),0.f,1.f); return simd_length(p-a-e*u); }
// no tree, and nobody else, may stand here
static bool taken(float x,float z){
    const float2 p=simd_make_float2(x,z),r=p-MIRROR; if(fabsf(simd_dot(r,MU))<MHL+3&&fabsf(simd_dot(r,MV))<MHW+3) return true;
    if(toSegment(p,WHALE_A,WHALE_B)<9||simd_distance(p,TURTLE)<6||simd_distance(p,DOLPHIN1)<6||simd_distance(p,DOLPHIN2)<6||simd_distance(p,MANTA)<6) return true;
    if(toSegment(p,ARC_A,ARC_B)<5) return true;
    if(x>1020&&x<1060&&z>-592&&z<-548) return true;
    for(const auto&s:smoothPaths()) for(size_t i=0;i+1<s.size();i+=2) if(toSegment(p,s[i],s[std::min(i+2,s.size()-1)])<4.2f) return true;
    return false;
}

// a quad laid on the ground, a little above it
static void laid(const CityGrid&G,Geo&g,float2 a,float2 b,float2 c,float2 d,float up,u8x4 col,u8x4 mr){ quad(g,onGround(G,a.x,a.y,up),onGround(G,b.x,b.y,up),onGround(G,c.x,c.y,up),onGround(G,d.x,d.y,up),col,mr); }

static void bench(Geo&g,float3 c,float yaw){
    const float3 f=v3(sinf(yaw),0,cosf(yaw)),r=v3(f.z,0,-f.x),up=v3(0,1,0);
    for(float k:{-.75f,.75f}) box(g,c+r*k+up*.24f,v3(.08f,.48f,.5f),yaw,POST,{120,130,0,0});
    for(int i=0;i<3;i++) box(g,c+f*(-.16f+i*.16f)+up*.5f,v3(1.9f,.05f,.13f),yaw,i==1?WOODL:WOOD,WOODMR);
    for(int i=0;i<2;i++) box(g,c-f*(.28f+i*.04f)+up*(.72f+i*.17f),v3(1.9f,.13f,.05f),yaw,WOOD,WOODMR);
}
static void parkLamp(CityGeo&O,Geo&g,float3 p){
    tube(g,{p-v3(0,.2f,0),p+v3(0,3.9f,0)},.085f,.06f,6,POST,{120,130,0,0});
    lathe(g,p+v3(0,3.9f,0),{simd_make_float2(.05f,0),simd_make_float2(.26f,.16f),simd_make_float2(.22f,.34f),simd_make_float2(.02f,.44f)},8,[&](int){ return u8x4{255,226,170,255}; },mon::LAMP(70));
    O.lamps.push_back({make_float4(p+v3(0,3.7f,0),15),make_float4(v3(1,.70f,.40f)*95,0),make_float4(0,-1,0,-.2f)});
}

// ---------------------------------------------------------------- the paths, with their benches, lamps and planted beds
static void walks(const CityGrid&G,CityGeo&O){
    Grown bed[2]; for(int k=0;k<2;k++){ for(int l=0;l<3;l++) flowerBed(bed[k].lod[l],l,k); bed[k].upto[0]=18; bed[k].upto[1]=60; bed[k].upto[2]=330; }
    const float W=2.4f; int metres=0,beds=0;
    for(const auto&s:smoothPaths()){ const int n=int(s.size());
        auto side=[&](int i){ const float2 d=simd_normalize(s[size_t(std::min(n-1,i+1))]-s[size_t(std::max(0,i-1))]); return simd_make_float2(-d.y,d.x); };
        for(int i=0;i+1<n;i++){ const float2 a=s[size_t(i)],b=s[size_t(i+1)],na=side(i),nb=side(i+1); if(!open_(G,a.x,a.y,W+.4f)||!open_(G,b.x,b.y,W+.4f)) continue; Geo&g=O.bPlain[size_t(nearBlock(a))];
            for(int k=0;k<2;k++){ const float u=-W+k*W,v=u+W; laid(G,g,a+na*u,a+na*v,b+nb*u,b+nb*v,.065f,((i/2+k)&1)?PALE:u8x4{204,194,174,255},M0); }          // above the pavements of the road mesh (.20)
            for(float k:{-1.f,1.f}) laid(G,g,a+na*(k*W),a+na*(k*(W+.28f)),b+nb*(k*W),b+nb*(k*(W+.28f)),.085f,EDGE,M0);
            metres++;
        }
        for(int i=6;i<n-4;i+=9){ const float2 a=s[size_t(i)],m=side(i); const float k=(i/9)&1?1.f:-1.f; Geo&g=O.bPlain[size_t(nearBlock(a))];
            const float2 b=a+m*(k*(W+.9f)); if(open_(G,b.x,b.y,1.1f)) bench(g,onGround(G,b.x,b.y,0),atan2f(-m.x*k,-m.y*k));
            const float2 l=a-m*(k*(W+.7f)); if((i/9)%2==0&&open_(G,l.x,l.y,.6f)) parkLamp(O,g,onGround(G,l.x,l.y,0));
            const float2 f=s[size_t(std::min(n-1,i+4))]-side(std::min(n-1,i+4))*(k*(W+2.1f)); if(open_(G,f.x,f.y,1.6f)){ bed[beds%3==0].at.push_back({simd_make_float4(f.x,onGround(G,f.x,f.y,-.03f).y,f.y,1.25f),simd_make_float4(h01(beds,93)*6.28f,0,0,h01(beds,94))}); beds++; }
        }
    }
    for(auto&b:bed) O.grown.push_back(std::move(b));
    printf("nice: %d m of paths in the Coulee verte, %d beds\n",metres,beds);
}

// ---------------------------------------------------------------- the mirror of water: wet granite and 128 jets
static void waterMirror(const CityGrid&G,CityGeo&O){
    const NiceMap&M=*G.real; const float cu=2*MHL/20,cv=2*MHW/7;
    for(int i=0;i<20;i++) for(int j=0;j<7;j++){ const float u=-MHL+i*cu,v=-MHW+j*cv; const float2 q[4]={mirrorAt(u,v),mirrorAt(u+cu,v),mirrorAt(u,v+cv),mirrorAt(u+cu,v+cv)};
        bool ok=true; for(float2 k:q) ok&=M.tarmac(k.x,k.y)>.15f&&!M.inHouse(k.x,k.y); if(!ok) continue; Geo&g=O.bPlain[size_t(nearBlock(q[0]))];
        laid(G,g,q[0],q[1],q[2],q[3],.04f,((i+j)&1)?u8x4{62,74,86,255}:u8x4{54,66,78,255},WET); }
    for(float v:{-MHW-.7f,MHW}) for(int i=0;i<40;i++){ const float u=-MHL+i*MHL/20; const float2 a=mirrorAt(u,v),b=mirrorAt(u+MHL/20,v); if(M.tarmac(a.x,a.y)<.2f||M.tarmac(b.x,b.y)<.2f||M.inHouse(a.x,a.y)) continue; laid(G,O.bPlain[size_t(nearBlock(a))],a,b,a+MV*.7f,b+MV*.7f,.08f,PALE,M0); }
    int jets=0;
    for(int i=0;i<16;i++) for(int j=0;j<8;j++){ const float2 p=mirrorAt(-MHL+(i+.5f)*MHL/8,-MHW+(j+.5f)*MHW/4); if(M.tarmac(p.x,p.y)<.4f||M.inHouse(p.x,p.y)) continue;
        Geo&g=O.bPlain[size_t(nearBlock(p))]; const float3 b=onGround(G,p.x,p.y,.04f),up=v3(0,1,0);
        const float ring=sinf(i*.55f)*.5f+cosf(j*.9f)*.5f,H=1.5f+1.1f*(ring+1)*.5f; const size_t from=g.v.size();
        const u8x4 col=(i/4+j/4)&1?u8x4{176,226,255,255}:u8x4{226,240,255,255};
        tube(g,{b,b+up*(H*.6f),b+up*H},.085f,.05f,5,col,NEON(18,60));
        for(int k=0;k<3;k++){ const float a=k*2.094f+i; tube(g,{b+up*H,b+up*(H+.06f)+v3(cosf(a),0,sinf(a))*.14f,b+up*(H-.35f)+v3(cosf(a),0,sinf(a))*.28f},.04f,.018f,3,col,NEON(16,60)); }
        for(size_t v=from;v<g.v.size();v++) g.v[v].uv={std::max(0.f,g.v[v].p.y-b.y),i*.7f+j*.45f};
        box(g,b+up*.01f,v3(.26f,.03f,.26f),0,(i/4+j/4)&1?u8x4{60,190,255,255}:u8x4{255,80,190,255},mon::LAMP(46)); jets++; }
    for(int i=0;i<4;i++) for(float v:{-5.f,5.f}){ const float2 p=mirrorAt(-25.f+i*16.7f,v); const float3 c=(i+(v>0))&1?v3(.15f,.65f,1.f):v3(1.f,.22f,.68f); O.lamps.push_back({make_float4(onGround(G,p.x,p.y,1.4f),14),make_float4(c*105,0),make_float4(0,1,0,-1)}); }
    printf("nice: %d water jets on the mirror\n",jets);
}

// ---------------------------------------------------------------- the wooden sea creatures of the playground
// a body along a spine: rings of (point, half width, half height); every few staves the wood is darker, and openings are left between ribs
struct Rib { float3 c; float w,h; };
static void body(Geo&g,const std::vector<Rib>&R,int n,int open){
    for(size_t i=0;i+1<R.size();i++){ const float3 d=normalize(R[i+1].c-R[i].c),r=normalize(cross(v3(0,1,0),d)),up=cross(d,r);
        auto at=[&](const Rib&q,float a){ return q.c+r*(cosf(a)*q.w)+up*(sinf(a)*q.h); };
        for(int k=0;k<n;k++){ const float a=6.2831853f*k/n,b=6.2831853f*(k+1)/n; if(open&&i>=2&&i+3<R.size()&&k%2==0&&sinf(a)>-.2f&&sinf(a)<.75f&&(i&1)) continue;
            quad(g,at(R[i],a),at(R[i],b),at(R[i+1],a),at(R[i+1],b),k%3==0?WOOD2:(k%3==1?WOOD:WOODL),WOODMR); }
        if(open) for(int k=0;k<n;k++){ const float a=6.2831853f*k/n,b=6.2831853f*(k+1)/n; tube(g,{at(R[i],a),at(R[i],b)},.09f,.09f,4,WOOD2,WOODMR); }
    }
}
static void fin(Geo&g,float3 root,float3 tip,float3 back,float th,u8x4 col){ const float3 n=normalize(cross(tip-root,back-root))*th; quad(g,root+n,back+n,tip+n,tip+n,col,WOODMR); quad(g,root-n,back-n,tip-n,tip-n,col,WOODMR); quad(g,root+n,tip+n,root-n,tip-n,col,WOODMR); quad(g,back+n,tip+n,back-n,tip-n,col,WOODMR); }
static void seaCreatures(const CityGrid&G,CityGeo&O){
    const float3 up=v3(0,1,0);
    for(int i=0;i<40;i++) for(int j=0;j<20;j++){                                   // soft ground round them
        const float2 c=(WHALE_A+WHALE_B)*.5f,u=simd_normalize(WHALE_B-WHALE_A),v=simd_make_float2(-u.y,u.x); const float a=-40+i*2.f,b=-18+j*1.6f; auto at=[&](float s,float t){ return c+u*s+v*t; };
        const float2 m=at(a+1,b+.8f); const float e=(a+1)*(a+1)/(38.f*38)+(b+.8f)*(b+.8f)/(14.5f*14.5f); if(e>1||!open_(G,m.x,m.y,1.7f)) continue;
        laid(G,O.bPlain[size_t(nearBlock(m))],at(a,b),at(a+2,b),at(a,b+1.6f),at(a+2,b+1.6f),.035f,e>.86f?SAND:(e<.16f||(e>.45f&&e<.55f)?u8x4{184,120,80,255}:SOFT),M0); }
    {   // the whale, thirty metres long: mouth open wide enough to walk in
        const float2 e=WHALE_B-WHALE_A; const float L=simd_length(e); const float3 f=v3(e.x/L,0,e.y/L),r=v3(f.z,0,-f.x),o=onGround(G,WHALE_A.x,WHALE_A.y,0);
        Geo&g=O.bPlain[size_t(farBlock(WHALE_A))];
        auto P=[&](float t,float y){ return o+f*(t*L)+up*y; };
        body(g,{{P(.00f,2.6f),.25f,.15f},{P(.07f,2.0f),.55f,.5f},{P(.18f,1.9f),1.2f,1.2f},{P(.30f,2.3f),2.2f,2.1f},{P(.43f,2.8f),3.0f,2.8f},{P(.57f,3.0f),3.4f,3.1f},{P(.70f,3.0f),3.4f,3.0f},{P(.82f,2.8f),3.0f,2.7f},{P(.93f,2.4f),2.4f,2.1f},{P(.99f,2.0f),1.5f,1.1f}},14,1);
        for(float s:{-1.f,1.f}){ fin(g,P(.08f,2.2f),P(-.08f,3.7f)+r*(s*3.8f),P(-.015f,2.7f),.14f,WOOD2); fin(g,P(.62f,1.3f)+r*(s*3.1f),P(.46f,.15f)+r*(s*5.6f),P(.72f,1.2f)+r*(s*3.2f),.14f,WOOD);
            box(g,P(.88f,3.3f)+r*(s*2.75f),v3(.5f,.5f,.5f),mon::Face(WHALE_A,WHALE_B,0).yaw(),{30,24,20,255},M0); }
        for(int k=0;k<5;k++){ const float a=k*1.2566f; tube(g,{P(.80f,5.4f),P(.80f,7.0f)+v3(cosf(a)*.5f,0,sinf(a)*.5f),P(.80f,6.4f)+v3(cosf(a)*1.4f,0,sinf(a)*1.4f)},.09f,.04f,4,{120,186,214,255},WOODMR); }
        for(float t:{.2f,.55f,.9f}) O.lamps.push_back({make_float4(P(t,.5f)+r*5.2f,12),make_float4(v3(1,.62f,.30f)*130,0),make_float4(0,1,0,-1)});
    }
    {   // the turtle, with its slide
        const float3 o=onGround(G,TURTLE.x,TURTLE.y,0),f=v3(.87f,0,.49f),r=v3(f.z,0,-f.x); Geo&g=O.bPlain[size_t(nearBlock(TURTLE))];
        std::vector<float2> shell; for(int i=0;i<=5;i++){ const float a=1.5707963f*i/5; shell.push_back(simd_make_float2(std::max(.05f,2.1f*cosf(a)),1.25f*sinf(a))); }
        lathe(g,o+up*.55f,shell,14,[&](int i){ return i&1?WOOD2:WOOD; },WOODMR);
        body(g,{{o+f*1.8f+up*.9f,.35f,.35f},{o+f*2.5f+up*1.25f,.55f,.5f},{o+f*3.1f+up*1.3f,.2f,.2f}},8,0);
        for(float a:{-1.f,1.f}) for(float b:{-1.f,1.f}) fin(g,o+f*(a*1.3f)+r*(b*1.3f)+up*.5f,o+f*(a*2.2f)+r*(b*2.5f)+up*.12f,o+f*(a*.6f)+r*(b*1.6f)+up*.45f,.1f,WOODL);
        quad(g,o-f*1.2f-r*.45f+up*1.55f,o-f*1.2f+r*.45f+up*1.55f,o-f*3.8f-r*.45f+up*.15f,o-f*3.8f+r*.45f+up*.15f,{184,190,196,255},{200,70,0,0});
        for(float b:{-.5f,.5f}) tube(g,{o-f*1.1f+r*b+up*1.8f,o-f*3.8f+r*b+up*.4f},.07f,.07f,5,WOOD2,WOODMR);
    }
    int k=0; for(float2 q:{DOLPHIN1,DOLPHIN2}){                                    // two dolphins in mid leap
        const float3 o=onGround(G,q.x,q.y,0),f=v3(.87f,0,.49f)*(k?-1.f:1.f),r=v3(f.z,0,-f.x); Geo&g=O.bPlain[size_t(nearBlock(q))];
        auto P=[&](float t,float y){ return o+f*t+up*y; };
        body(g,{{P(-3.2f,.5f),.12f,.12f},{P(-2.2f,1.6f),.3f,.32f},{P(-.9f,2.6f),.6f,.65f},{P(.5f,2.9f),.65f,.7f},{P(1.8f,2.5f),.45f,.5f},{P(2.5f,2.0f),.2f,.22f},{P(3.2f,1.5f),.06f,.06f}},10,0);
        fin(g,P(-.4f,3.2f),P(-1.0f,4.4f),P(.5f,3.5f),.07f,WOOD2); for(float s:{-1.f,1.f}){ fin(g,P(-3.1f,.55f),P(-3.9f,.2f)+r*(s*1.1f),P(-2.8f,.8f),.06f,WOOD2); fin(g,P(.5f,2.4f)+r*(s*.55f),P(-.3f,1.4f)+r*(s*1.4f),P(1.0f,2.4f)+r*(s*.55f),.06f,WOOD); }
        tube(g,{P(0,-.2f),P(0,2.4f)},.14f,.12f,6,POST,{120,130,0,0});
        O.lamps.push_back({make_float4(P(0,.4f)+r*2.f,9),make_float4(v3(.25f,.70f,1.f)*90,0),make_float4(0,1,0,-1)}); k++; }
    {   // the manta ray, lying flat
        const float3 o=onGround(G,MANTA.x,MANTA.y,0),f=v3(.87f,0,.49f),r=v3(f.z,0,-f.x); Geo&g=O.bPlain[size_t(nearBlock(MANTA))];
        const float3 mid=o+up*.9f; for(float s:{-1.f,1.f}){ const float3 tip=o+r*(s*3.f)+up*.18f; quad(g,mid+f*1.4f,mid-f*1.1f,tip+f*.1f,tip-f*.2f,WOOD,WOODMR); }
        tube(g,{mid-f*1.1f,o-f*2.6f+up*.4f,o-f*3.8f+up*.5f},.14f,.05f,5,WOOD2,WOODMR); for(float s:{-1.f,1.f}) tube(g,{mid+f*1.3f+r*(s*.35f),mid+f*2.0f+r*(s*.45f)+up*.1f},.14f,.08f,5,WOOD2,WOODMR);
    }
}

// ---------------------------------------------------------------- the great steel arc of the Jardin Albert Ier
static void steelArc(const CityGrid&G,CityGeo&O){
    const float2 m=(ARC_A+ARC_B)*.5f; const float half=simd_distance(ARC_A,ARC_B)*.5f,A=1.0079f,R=half/sinf(A); const float2 u=simd_normalize(ARC_B-ARC_A); const float base=G.elevation(m.x,m.y);
    Geo&g=O.bPlain[size_t(farBlock(m))]; const float3 t=v3(u.x,0,u.y),n=v3(-u.y,0,u.x),up=v3(0,1,0);
    auto at=[&](int i,float grow,float side){ const float a=-A+2*A*i/32.f; return v3(m.x,base-R*cosf(A),m.y)+t*(sinf(a)*(R+grow))+up*(cosf(a)*(R+grow))+n*side; };
    for(int i=0;i<32;i++){ quad(g,at(i,-.45f,.4f),at(i+1,-.45f,.4f),at(i,.45f,.4f),at(i+1,.45f,.4f),STEELARC,{190,110,0,0}); quad(g,at(i+1,-.45f,-.4f),at(i,-.45f,-.4f),at(i+1,.45f,-.4f),at(i,.45f,-.4f),STEELARC,{190,110,0,0});
        quad(g,at(i,.45f,.4f),at(i+1,.45f,.4f),at(i,.45f,-.4f),at(i+1,.45f,-.4f),STEELARC,{190,110,0,0}); quad(g,at(i+1,-.45f,.4f),at(i,-.45f,.4f),at(i+1,-.45f,-.4f),at(i,-.45f,-.4f),STEELARC,{190,110,0,0}); }
    for(float2 p:{ARC_A,ARC_B}){ box(g,onGround(G,p.x,p.y,.05f),v3(2.4f,.5f,1.8f),atan2f(-u.y,u.x),EDGE,M0); O.lamps.push_back({make_float4(onGround(G,p.x,p.y,.8f)+n*1.6f,22),make_float4(v3(1,.55f,.28f)*260,0),make_float4(0,1,0,-1)}); }
}

// ---------------------------------------------------------------- the ground under the letters: the quay carried round the point, from the
// road to a wall on the sea. Same line, height and colours as the rest of that sea front, so that the two meet without a step.
static void point(const CityGrid&G,CityGeo&O){
    const NiceMap&M=*G.real; const auto loop=G.raceLoop("chateau"); if(loop.size()<8) return;
    struct At { float2 road,n; float kerb,edge,y; bool coast; };          // coast: the way runs along the sea here, not round the point
    std::vector<At> all;
    for(size_t i=0;i<loop.size();i+=2){
        const float2 p=loop[i]; if(p.x<860||p.x>1275||p.y>-440) continue; const float2 t=simd_normalize(loop[(i+2)%loop.size()]-p); if(t.x<-.3f) continue;
        const float2 n=simd_make_float2(t.y,-t.x); float kerb=2.f; while(kerb<14&&M.tarmac(p.x+n.x*kerb,p.y+n.y*kerb)<1.4f) kerb+=.5f;
        float edge=kerb; while(edge<45&&M.height(p.x+n.x*edge,p.y+n.y*edge)>.2f) edge+=1.f; if(edge>=45||edge<kerb+1) continue;
        all.push_back({p,n,kerb,edge,M.height(p.x,p.y)+.23f,t.x>=.15f});
    }
    int from=-1,to=-1; for(int i=0;i<int(all.size());i++){ if(all[size_t(i)].coast&&all[size_t(i)].road.y>-550) from=i; if(from>=0&&to<0&&all[size_t(i)].coast&&all[size_t(i)].road.y<-586) to=i; }
    if(from<0||to<=from) return;
    auto edgeAt=[&](int i){ float s=0; int k=0; for(int q=i,c=0;q>=0&&c<4;q--) if(all[size_t(q)].coast||(i>from&&i<to)){ s+=all[size_t(q)].edge; k++; c++; }
        for(int q=i+1,c=0;q<int(all.size())&&c<3;q++) if(all[size_t(q)].coast||(i>from&&i<to)){ s+=all[size_t(q)].edge; k++; c++; }
        return std::max(all[size_t(i)].kerb+1.5f,s/std::max(1,k)-.5f); };
    const float3 up=v3(0,1,0); const u8x4 stone={196,172,140,255},cope={232,222,202,255},paved={150,122,108,255},white={236,236,230,255},rough={0,222,0,0},satin={80,120,0,0};
    for(int i=from;i<to;i++){
        const At&a=all[size_t(i)],&b=all[size_t(i+1)]; const float ea=edgeAt(i),eb=edgeAt(i+1);
        auto A=[&](float d,float y){ const float2 q=a.road+a.n*d; return v3(q.x,y,q.y); }; auto B=[&](float d,float y){ const float2 q=b.road+b.n*d; return v3(q.x,y,q.y); };
        Geo&W=O.bPlain[size_t(farBlock(a.road))],&D=O.bPlain[size_t(nearBlock(a.road))];
        quad(W,A(a.kerb,a.y),B(b.kerb,b.y),A(ea,a.y),B(eb,b.y),paved,rough);
        quad(W,A(ea+.25f,-1.2f),B(eb+.25f,-1.2f),A(ea,a.y),B(eb,b.y),stone,rough);
        quad(W,A(ea+.04f,a.y-.35f),B(eb+.04f,b.y-.35f),A(ea+.22f,a.y),B(eb+.22f,b.y),cope,rough);
        quad(W,A(ea-.45f,a.y+.06f),B(eb-.45f,b.y+.06f),A(ea+.22f,a.y+.06f),B(eb+.22f,b.y+.06f),cope,rough);
        const float3 ra=A(ea-.15f,a.y),rb=B(eb-.15f,b.y); const float len=length(rb-ra);
        for(float y:{1.05f,.58f}) tube(D,{ra+up*y,rb+up*y},y>1?.045f:.025f,y>1?.045f:.025f,y>1?6:4,white,satin);
        for(float u=0;u<len;u+=1.8f){ const float3 p=ra+(rb-ra)*(u/std::max(len,.1f)); tube(D,{p,p+up*1.05f},.035f,.035f,5,white,satin); }
        if(i==from) quad(W,A(a.kerb,-1.2f),A(ea,-1.2f),A(a.kerb,a.y),A(ea,a.y),stone,rough);          // closed at both ends
        if(i+1==to) quad(W,B(b.kerb,-1.2f),B(eb,-1.2f),B(b.kerb,b.y),B(eb,b.y),stone,rough);
    }
}
// ---------------------------------------------------------------- I (heart) AZURA BAY, on the quay under the Chateau, the bay behind
static const char* glyph(char c){
    switch(c){
        case '#': return "0014 1024 0121 0323";
        case 'I': return "1014";
        case 'A': return "0003 0314 1423 2320 0222";
        case 'Z': return "0424 2400 0020";
        case 'U': return "0400 0020 2024";
        case 'R': return "0004 0414 1423 2312 1202 1220";
        case 'B': return "0004 0414 1423 2312 1202 1221 2110 1000";
        case 'Y': return "0412 2412 1210";
    }
    return "";
}
// a thick flat bar from one point of the letter to another: white in front and behind, navy round its sides
static void bar(Geo&g,const Face&f,float2 a,float2 b,float th,float depth,u8x4 front,u8x4 side,float lift){
    const float2 d=simd_normalize(b-a)*(th*.5f),m=simd_make_float2(-d.y,d.x); const float2 q[4]={a-d-m,b+d-m,b+d+m,a-d+m}; const float z0=-depth*.5f-lift,z1=depth*.5f+lift;
    auto P=[&](int i,float z){ return f.P(q[i].x,q[i].y,z); };
    quad(g,P(0,z1),P(1,z1),P(3,z1),P(2,z1),front,NEON(5,90)); quad(g,P(1,z0),P(0,z0),P(2,z0),P(3,z0),front,NEON(3,90));
    for(int i=0;i<4;i++){ const int j=(i+1)&3; quad(g,P(i,z0),P(j,z0),P(i,z1),P(j,z1),side,{40,80,0,0}); }
}
static void loveSign(const CityGrid&G,CityGeo&O){
    const float2 A=simd_make_float2(1051.7f,-579.2f),B=simd_make_float2(1049.7f,-558.8f); const float H=2.9f,W=1.35f,TH=.40f,DEPTH=.6f,GAP=.52f;
    const char*text="#I* AZURA BAY"; auto wide=[&](char c){ return c==' '?.55f:c=='*'?2.5f:c=='I'?TH:W; };
    float len=-GAP; for(const char*c=text;*c;c++) len+=wide(*c)+GAP;
    const float2 mid=(A+B)*.5f,t=simd_normalize(B-A); const Face line(mid-t*(len*.5f),mid+t*(len*.5f),0);
    Geo&g=O.bPlain[size_t(farBlock(mid))]; const u8x4 white={250,250,248,255},navy={22,40,92,255},red={230,26,52,255},darkred={120,8,30,255},cyan={40,214,255,255},pink={255,52,168,255};
    float u=0; int no=0;
    for(const char*c=text;*c;c++,no++){ const float w=wide(*c); if(*c==' '){ u+=w+GAP; continue; }
        const float3 c3=line.P(u+w*.5f,0,0); const float base=onGround(G,c3.x,c3.z,.25f).y; Face f=line; f.o.y=base;
        mon::slab(g,line,u-GAP*.5f,u+w+GAP*.5f,base-.9f,base-.04f,DEPTH+.6f,{40,52,88,255},{30,90,0,0},-(DEPTH+.6f)*.5f+.04f);
        if(*c=='*'){ std::vector<float2> h; for(int i=0;i<36;i++){ const float a=6.2831853f*i/36; const float sx=16*powf(sinf(a),3),sy=13*cosf(a)-5*cosf(2*a)-2*cosf(3*a)-cosf(4*a); h.push_back(simd_make_float2(u+w*.5f+sx/32.f*w,(sy+17.f)/29.f*H)); }
            const float2 heart=simd_make_float2(u+w*.5f,H*.6f);
            for(int i=0;i<36;i++){ const float2 p=h[size_t(i)],q=h[size_t((i+1)%36)]; auto P=[&](float2 s,float z){ return f.P(s.x,s.y,z); };
                mon::tri(g,P(heart,DEPTH*.5f),P(p,DEPTH*.5f),P(q,DEPTH*.5f),red,NEON(8,60)); mon::tri(g,P(heart,-DEPTH*.5f),P(q,-DEPTH*.5f),P(p,-DEPTH*.5f),red,NEON(5,60));
                quad(g,P(p,-DEPTH*.5f),P(q,-DEPTH*.5f),P(p,DEPTH*.5f),P(q,DEPTH*.5f),darkred,{40,80,0,0}); tube(g,{P(p,DEPTH*.5f+.06f),P(q,DEPTH*.5f+.06f)},.055f,.055f,5,pink,NEON(34)); }
        } else { int k=0; for(const char*s=glyph(*c);s[0];s+=s[4]?5:4,k++){
                const float2 p=simd_make_float2(u+(*c=='I'?w*.5f:(s[0]-'0')*w*.5f),TH*.5f+(s[1]-'0')*(H-TH)*.25f),q=simd_make_float2(u+(*c=='I'?w*.5f:(s[2]-'0')*w*.5f),TH*.5f+(s[3]-'0')*(H-TH)*.25f);
                const bool hash=*c=='#'; bar(g,f,p,q,hash?TH*.8f:TH,DEPTH,hash?red:white,hash?darkred:navy,.004f*k);
                tube(g,{f.P(p.x,p.y,DEPTH*.5f+.07f),f.P(q.x,q.y,DEPTH*.5f+.07f)},.035f,.035f,5,cyan,NEON(30)); } }
        u+=w+GAP; }
    for(int i=0;i<5;i++){ const float3 p=line.P(len*(i+.5f)/5,0,4.f); const float3 col=(i&1)?v3(.15f,.70f,1.f):v3(1.f,.18f,.62f); O.lamps.push_back({make_float4(p.x,G.elevation(p.x,p.z)+1.2f,p.z,11),make_float4(col*70,0),make_float4(0,1,0,-1)}); }
    printf("nice: I love Azura Bay, %.1f m of letters\n",len);
}
static void build(const CityGrid&G,CityGeo&O){ walks(G,O); waterMirror(G,O); seaCreatures(G,O); steelArc(G,O); point(G,O); loveSign(G,O); }
}
