// The houses, lamps, lights and trees of the real 1:1 Nice. Every footprint and height comes from IGN; colours and windows are ours.
// Included at the end of city.mm, whose walls, lamps and shop fronts it uses.
#pragma once
#include "nicemap.h"
#include "niceways.h"
#include "career.h"
#include "nicesaleyaway.h"
#include "stunt.h"
#include "nicecape.h"
#include "niceheights.h"
#include "nicefastway.h"

namespace nicetown {
static bool garageAt(float2 mid);
namespace green { static bool taken(float x,float z); }
constexpr int FAR_N=32, NEAR_N=64, FAR_W=48, NEAR_W=96; constexpr float FAR_M=256, NEAR_M=128;                       // blocks: walls and roofs are seen from anywhere, details only from nearby. W of them from west to east, N from south to north
static int farBlock(float2 p){ return std::clamp(int((p.y+4096)/FAR_M),0,FAR_N-1)*FAR_W+std::clamp(int((p.x+4096)/FAR_M),0,FAR_W-1); }
static int nearBlock(float2 p){ return FAR_N*FAR_W+std::clamp(int((p.y+4096)/NEAR_M),0,NEAR_N-1)*NEAR_W+std::clamp(int((p.x+4096)/NEAR_M),0,NEAR_W-1); }

static void globeLamp(Geo&P,int l); static bool seaSide(const NiceMap&M,float x,float z); static float seaKerb(const NiceMap&M,float x); static void negrescoFront(Geo&P,float3 a,float3 b,float base,float top,const Spec&s,int bays); static void palmTree(Geo&g,int l); static bool isNegresco(const NiceMap::House& h); static bool isMonument(const NiceMap::House& h); static void negrescoRoof(const NiceMap& M,const NiceMap::House& h,CityGeo& O,float eaves); static void negrescoDress(Geo&P,float3 a,float3 b,float base,float top,const Spec&s,int bays);
static bool byThePort(float2 p);
// the houses that look onto the Promenade
static bool onSeaFront(float2 p){ const float d=p.y-promKerb(p.x); return p.x>-2100&&p.x<400&&d>0&&d<110; }
// the tall houses round Place Rossetti, known by where they stand: 1 red, 2 salmon (south), 3 yellow, 4 ochre (east), 5 yellow, 6 pale ochre (north), 7 orange (south-east)
static int rossettiHouse(const NiceMap::House& h){ static const float AT[][2]={{819.2f,-220.1f},{832.6f,-221.7f},{853.7f,-203.6f},{857.8f,-214.1f},{843.5f,-185.4f},{829.3f,-182.7f},{846.2f,-228.4f}}; for(int i=0;i<7;i++) if(fabsf(h.c.x-AT[i][0])<1.5f&&fabsf(h.c.y-AT[i][1])<1.5f) return i+1; return 0; }
static void rossettiDress(CityGeo&O,Geo&P,float3 a,float3 b,float base,float top,const Spec&s,int bays,int r,bool bare);
static void rossettiSquare(const CityGrid& G,CityGeo& O);
namespace oldtown { static std::vector<float2> lit; static int count[4]; static void begin(CityGeo&O); static bool lane(const CityGrid& G,float2 a,float2 b,float& width); static void dress(const CityGrid& G,CityGeo&O,Geo&P,Geo&E,float2 a,float2 b,float base,float top,const Spec&s,int bays,float width,int kind,int seed); }          // see niceoldtown.h
namespace centre { static const float2 HEART={1135.f,196.f}; }          // the statue of Place Garibaldi (see nicecentre.h)
static bool ontoRossetti(float2 a,float2 b){ const float2 d=simd_normalize(b-a),n=simd_make_float2(d.y,-d.x),to=simd_make_float2(828.f,-203.f)-(a+b)*.5f; return simd_length(to)<30&&simd_dot(simd_normalize(to),n)>.35f; }          // does this wall look onto the square
// what a house looks like, from where it stands and how tall it is
static Spec specOf(const CityGrid& G,const NiceMap::House& h,int seed){
    const int d=G.districtId(h.c.x,h.c.y)-20; const float H=h.top-h.lo; auto R=[&](int k){ return h01(seed*13+k*3,seed*7+k*5+1); };
    const bool old=d==3||d==4||d==6||(d==5&&H<20), tall=H>27||h.floors>9;
    Spec s=specFor(old?(d==4?4:1):(d==0||d==1||d==13||d==10)?0:d>=16?5:3,seed,d<=1);
    static const float3 MODERN[5]={v3(.88f,.84f,.76f),v3(.82f,.78f,.70f),v3(.90f,.88f,.84f),v3(.84f,.74f,.60f),v3(.78f,.76f,.74f)};
    if(tall){ s.tint=MODERN[int(R(7)*4.99f)]; s.ww=.60f; s.bay=3.1f; s.shutters=false; s.mat=2; }
    if(d==2&&H>12){ s.tint=v3(.80f,.30f,.20f); s.shutters=true; }                                 // Place Masséna is Pompeian red all round
    if(h.nature==1){ s.tint=v3(.88f,.78f,.58f); s.nf=0; s.gk=0; s.shutters=false; s.style=4; s.bay=4.6f; }   // a church: lit by projectors after dark
    else if(h.nature==3||h.use==4){ s.tint=v3(.70f,.69f,.66f); s.style=1; s.gk=0; s.shutters=false; s.mat=2; }
    if(onSeaFront(h.c)&&h.nature==0){ static const float3 PALE[6]={v3(.96f,.93f,.86f),v3(.97f,.96f,.92f),v3(.94f,.89f,.77f),v3(.92f,.87f,.80f),v3(.93f,.81f,.74f),v3(.91f,.82f,.61f)}; s.tint=PALE[int(R(9)*(R(10)<.9f?4.99f:5.99f))]; s.mat=1; s.shutters=R(11)<.25f; }          // the front on the sea is pale
    if(h.nature==0&&H<32&&byThePort(h.c)){ static const float3 LIGURE[5]={v3(.78f,.30f,.18f),v3(.90f,.55f,.20f),v3(.94f,.72f,.30f),v3(.86f,.46f,.32f),v3(.95f,.82f,.52f)}; s.tint=LIGURE[int(R(12)*4.99f)]; s.mat=1; s.shutters=true; }   // the ochre and red fronts round the port
    if(h.nature==0&&G.real->onCoast(h.c.x,h.c.y)){ static const float3 VILLA[7]={v3(.95f,.90f,.78f),v3(.93f,.80f,.58f),v3(.90f,.66f,.44f),v3(.96f,.94f,.88f),v3(.90f,.58f,.42f),v3(.94f,.84f,.66f),v3(.86f,.72f,.52f)}; s.tint=VILLA[int(R(13)*6.99f)]; s.style=0; s.gk=0; s.mat=1; s.shutters=R(14)<.7f; }          // the villas of the corniche: ochre and cream
    if(heights::above(h.c.x,h.c.y)){          // on the heights the nights are quiet: no neon, and the palaces of Cimiez, pale and lit from below
        const bool palace=d==18&&H>17&&h.nature==0; if(palace){ static const float3 PALACE[4]={v3(.97f,.93f,.84f),v3(.96f,.89f,.75f),v3(.95f,.94f,.90f),v3(.95f,.84f,.70f)}; s.tint=PALACE[int(R(15)*3.99f)]; s.ww=.42f; s.wh=.66f; } if(d==25&&h.nature==0) s.tint=v3(.95f,.92f,.84f);
        for(int k=0;k<256;k++){ const int q=(s.seed+k)&255; const float p=h01(q,301); if(h01(q,303)>=.46f&&(palace?p<.34f:p>.72f)){ s.seed=q; break; } } }          // see nightFront
    if(isNegresco(h)){ s.tint=v3(1.f,1.f,1.f); s.style=0; s.mat=1; s.shutters=false; s.bay=3.3f; s.ww=.42f; s.wh=.66f; }
    if(h.nature==0&&h.floors==0&&simd_distance(h.c,simd_make_float2(1008.f,272.f))<42.f){ s.tint=v3(1.f,.98f,.95f); s.style=1; s.gk=0; s.nf=0; s.shutters=false; s.mat=2; }          // the museum of modern art
    if(h.nature==0&&H<30&&simd_distance(h.c,centre::HEART)<82.f){ s.tint=v3(.92f,.64f,.22f); s.mat=1; s.shutters=true; s.style=0; }
    if(h.nature==0&&H<32&&oldTownAt(h.c.x,h.c.y)){          // the old town: ochre, orange and yellow renders, here and there a red or a salmon one, green shutters
        static const float3 OLD[8]={v3(.90f,.57f,.17f),v3(.86f,.40f,.11f),v3(.95f,.72f,.28f),v3(.88f,.50f,.14f),v3(.94f,.66f,.22f),v3(.76f,.31f,.10f),v3(.66f,.20f,.11f),v3(.86f,.47f,.28f)}; s.tint=OLD[int(R(17)*7.99f)]; s.style=0; s.mat=1; s.shutters=true; }
    if(const int r=rossettiHouse(h)){ static const float3 TINT[7]={v3(.66f,.16f,.09f),v3(.80f,.34f,.18f),v3(.88f,.60f,.20f),v3(.84f,.43f,.13f),v3(.90f,.64f,.24f),v3(.86f,.66f,.36f),v3(.84f,.46f,.16f)};
        s.tint=TINT[r-1]; s.style=0; s.mat=1; s.shutters=true; s.seed=s.seed/5*5+(r==2||r==5?3:1); s.bay=2.5f; s.ww=.42f; s.wh=.64f; s.gk=1; }                  // warm renders and green shutters
    return s;
}
static void signals(const CityGrid& G,CityGeo& O){
    for(int ei=0;ei<int(G.edges.size());++ei) for(int dir:{-1,1}){
        const auto& road=G.edges[size_t(ei)]; const int group=road.signalFor(dir); if(group<0) continue; float x,z,yaw;
        for(float off=road.halfW+.75f;;off-=.25f){ G.edgePose(ei,dir>0?road.len-road.stopB:road.stopA,dir,off,x,z,yaw); if(off<road.halfW+.3f||!G.real->inHouse(x,z)) break; }
        const float3 p=v3(x,G.elevation(x,z)+.15f,z),up=v3(0,1,0),forward=v3(sinf(yaw),0,cosf(yaw)),right=v3(forward.z,0,-forward.x); Geo&mesh=O.bPlain[size_t(nearBlock(simd_make_float2(x,z)))]; const u8x4 body={34,40,47,255},mat={75,137,0,0};
        tube(mesh,{p-up*.22f,p+up*4.4f},.10f,.072f,8,body,mat); tube(mesh,{p+up*4.35f,p+up*4.35f-right*1.6f},.07f,.06f,8,body,mat); const float3 head=p+up*3.79f-right*1.55f; box(mesh,head,v3(.47f,1.30f,.29f),yaw,body,mat);
        const u8x4 colors[]={{255,24,12,255},{255,161,9,255},{8,255,124,255}};
        for(int i=0;i<3;++i){ const float3 face=head+up*((1-i)*.40f)-forward*.15f; box(mesh,face+up*.17f-forward*.06f,v3(.39f,.035f,.18f),yaw,body,mat); tube(mesh,{face,face-forward*.045f},.155f,.001f,12,colors[i],{0,70,0,uint8_t(SIGNAL_TAG+3*group+i)}); }
    }
}
// streets go on behind the barrier, the map does not
static void barriersAt(const CityGrid& G,CityGeo& O){
    for(const auto& s:G.staticSolids){ const float y=G.elevation(s.cx,s.cz),yaw=atan2f(s.sn,s.cs); const float3 c=v3(s.cx,y,s.cz),rt=v3(s.cs,0,-s.sn); Geo&g=O.bPlain[size_t(nearBlock(simd_make_float2(s.cx,s.cz)))];
        box(g,c+v3(0,.42f,0),v3(2*s.hx,.84f,.5f),yaw,{176,172,164,255},{0,225,0,0}); const int n=std::max(2,int(2*s.hx/.8f)); for(int i=0;i<n;i++) box(g,c+rt*((i+.5f)/n*2-1)*s.hx+v3(0,1.15f,0),v3(2*s.hx/n,.34f,.10f),yaw,i&1?u8x4{214,34,26,255}:u8x4{238,236,230,255},{0,120,40,0});
        for(float k:{-1.f,1.f}) box(g,c+rt*(k*(s.hx-.3f))+v3(0,.95f,0),v3(.12f,1.0f,.12f),yaw,STEEL,SM); }
}
// is there a fast road here, less than so high above the ground or cut into it
static bool underRoad(const CityGrid& G,float x,float z,float high){ const NiceWays*F=niceWays(); NiceWays::Hit h; if(!F||!F->near(x,z,1.2f)) return false; const float y=G.elevation(x,z); if(!F->find(x,z,1e4f,0,1e9f,h)) return true; return h.h-y<high&&h.h>y-3; }
static void lampsAlong(const CityGrid& G,CityGeo& O){
    std::vector<Light> none; Grown kind[4]; const float REACH[3]={.7f,1.5f,2.2f};
    for(int k=0;k<4;k++){ if(k<3) lamp(kind[k].lod[0],none,v3(0,0,0),v3(0,0,1),REACH[k],v3(1,.72f,.42f),1); else for(int l=0;l<3;l++) globeLamp(kind[k].lod[l],l); const float U[3]={30,90,380}; for(int l=0;l<3;l++) kind[k].upto[l]=U[l]; }
    const float3 WARM=v3(1,.72f,.42f),PROM=v3(1,.78f,.50f);
    for(int ei=0;ei<int(G.edges.size());ei++){
        const auto& e=G.edges[size_t(ei)]; const auto& m=G.real->edges[size_t(ei)]; if(e.len<14) continue;
        const float step=e.pedestrian?24.f:e.isMain?30.f:34.f; int k=ei&1;
        for(float s=std::max(7.f,m.trimA+3);s<e.len-std::max(6.f,m.trimB+2);s+=step,k++) for(int side:{1,-1}){
            const float sd=(k&1)?float(side):-float(side); float x,z,yaw; G.edgePose(ei,s,1,sd*(e.halfW+.85f),x,z,yaw); const float2 q=simd_make_float2(x,z); if((q.x>806&&q.x<851&&q.y>-221&&q.y<-188)||(e.pedestrian&&oldTownAt(x,z))||hypotf(x-cape::X,z-cape::Z)<85) continue;          // Place Rossetti and the lanes of the old town have their own lanterns, and the garden of the villa its view
            if(G.real->inHouse(x,z)||(!e.pedestrian&&G.real->tarmac(x,z)<.45f)||G.elevation(x,z)<.8f||underRoad(G,x,z,9.5f)) continue;       // try the other pavement
            if(e.seafront&&seaSide(*G.real,x,z)) break;                                                     // the sea side has its own row, below
            const float3 f=v3(sinf(yaw),0,cosf(yaw)),in=v3(-f.z*sd,0,f.x*sd),p=v3(x,G.elevation(x,z)+.15f,z); const int type=e.seafront?3:e.pedestrian?0:e.halfW<2.9f?1:2; Geo scrap; (void)q;
            if(type==3) promLamp(scrap,O.lamps,p,in,PROM,430); else lamp(scrap,O.lamps,p,in,REACH[type],WARM,e.pedestrian?230:e.isMain?470:360);
            kind[type].at.push_back({simd_make_float4(p.x,p.y,p.z,1),simd_make_float4(atan2f(in.x,in.z),0,0,.5f)});
            break;
        }
    }
    for(float x=-2085;x<990;x+=30){ const float a=seaKerb(*G.real,x-1),b=seaKerb(*G.real,x+1); if(a>1e8f||b>1e8f||fabsf(b-a)>1.6f) continue;          // sea side of the Promenade: every 30 m
        const float2 t=simd_normalize(simd_make_float2(2,b-a)); const float z=(a+b)*.5f-1.15f/t.x; if(!G.real->clear(x,z,.4f)) continue; const float3 in=v3(-t.y,0,t.x),p=v3(x,G.elevation(x,z)+.15f,z); Geo scrap; promLamp(scrap,O.lamps,p,in,PROM,430);
        kind[3].at.push_back({simd_make_float4(p.x,p.y,p.z,1),simd_make_float4(atan2f(in.x,in.z),0,0,.5f)}); }
    for(auto&k:kind) O.grown.push_back(std::move(k));
}
// a moulding or a slab against a wall: front, top and underside; nobody ever sees its back or its ends
static void ledge(Geo&P,float3 c,float3 t,float3 n,float w,float h,float d,u8x4 col,u8x4 mr){
    const float3 a=c-t*(w*.5f)+n*(d*.5f),b=c+t*(w*.5f)+n*(d*.5f),u=v3(0,h*.5f,0),k=n*d; quad(P,b-u,a-u,b+u,a+u,col,mr); quad(P,b+u,a+u,b+u-k,a+u-k,col,mr); quad(P,a-u,b-u,a-u-k,b-u-k,col,mr);
}
// one side of a house that looks onto a street: cornice, string course, balconies, shutters
static void frontage(Geo&P,float3 a,float3 b,float base,float top,const Spec&s,int bays,bool rich,bool sea){
    const float3 d=b-a; const float w=length(v3(d.x,0,d.z)); const float3 t=v3(d.x/w,0,d.z/w),n=v3(t.z,0,-t.x),c=v3((a.x+b.x)*.5f,base,(a.z+b.z)*.5f); const float bay=w/std::max(1,bays),win=bay*s.ww; const float3 up=v3(0,1,0);
    const u8x4 trim={238,228,204,255},iron={34,36,40,255},sm={0,190,0,0}; static const u8x4 SHUT[5]={{41,90,77,255},{69,115,93,255},{53,94,117,255},{97,132,126,255},{61,94,74,255}};
    ledge(P,v3(c.x,top-.20f,c.z)+n*.16f,t,n,w+.2f,.36f,.50f,trim,sm); if(s.nf>1) ledge(P,c+n*.09f+up*(s.gh-.08f),t,n,w+.05f,.28f,.30f,trim,sm);
    if(s.style!=0||s.nf<1) return;
    for(int f=0;f<s.nf;f++) for(int i=0;i<bays;i++){
        const float sill=s.gh+(f+s.sill)*s.fh,height=s.fh*s.wh; if(base+sill+height>top-.3f) break; const float3 o=c+t*((i+.5f)*bay-w*.5f)+up*sill; const int id=s.seed*53+f*17+i;
        if(s.shutters){ const float width=std::min(.55f,(bay-win)*.45f); const u8x4 col=SHUT[s.seed%5]; for(float sd:{-1.f,1.f}){ const float3 h=o+t*(sd*(win*.5f+.03f))+n*.05f,z=h+t*(sd*width)+n*(h01(id,int(sd)+3)<.2f?.32f:.03f); quad(P,sd>0?h:z,sd>0?z:h,(sd>0?h:z)+up*height,(sd>0?z:h)+up*height,col,{0,196,0,152}); } }
        if(sea?f%2==1&&(i+s.seed)%2:!rich||(f+1)%2==0||(i+s.seed)%2) continue;
        ledge(P,o+n*.20f-up*.06f,t,n,win+.36f,.12f,.48f,trim,sm); const float3 r=o+n*.42f; ledge(P,r+up*.86f,t,n,win+.24f,.05f,.05f,iron,DM);
        const int rods=sea?8:5; for(int j=0;j<=rods;j++){ const float3 q=r+t*((win+.2f)*(float(j)/rods-.5f)); quad(P,q,q+t*.03f,q+up*.86f,q+t*.03f+up*.86f,iron,DM); }
    }
}
#include "barfront.h"
// a white awning and a few white parasols in front of a ground floor facing the sea
static void terraceOnSea(const NiceMap&M,const CityGrid&G,Geo&P,float3 a,float3 b,int seed){
    const float3 d=b-a; const float w=length(d); const float3 t=d/w,n=v3(t.z,0,-t.x),up=v3(0,1,0); const u8x4 white={246,244,238,255},fold={228,224,214,255},cloth={0,200,0,0},post={150,154,158,255};
    const float wide=w-1.f; const int m=std::max(2,int(wide/.9f));
    for(int k=0;k<m;k++){ const float3 p=a+t*(.5f+wide*k/m)+up*3.15f+n*.12f,q=p+t*(wide/m),o=n*1.7f-up*.55f; quad(P,p,q,p+o,q+o,k&1?white:fold,cloth); quad(P,p+o,q+o,p+o-up*.24f,q+o-up*.24f,k&1?white:fold,cloth); }
    for(int k=0,num=std::min(4,int(w/3.6f));k<num;k++){ float3 p=a+t*(w*(k+.5f)/num)+n*3.4f; if(!M.clear(p.x,p.z,1.5f)||M.inHouse(p.x,p.z)||h01(seed+k,13)<.3f) continue; p.y=G.elevation(p.x,p.z)+.15f;
        tube(P,{p,p+up*2.5f},.035f,.03f,6,post,DM); lathe(P,p+up*2.15f,{simd_make_float2(1.3f,0),simd_make_float2(.7f,.26f),simd_make_float2(.03f,.44f)},8,[&](int){ return white; },cloth);
        tube(P,{p,p+up*.74f},.05f,.05f,6,post,DM); lathe(P,p+up*.74f,{simd_make_float2(.42f,0),simd_make_float2(.42f,.04f),simd_make_float2(.02f,.05f)},10,[&](int){ return post; },DM); }
}
static void houses(const CityGrid& G,CityGeo& O){
    const NiceMap& M=*G.real; int shops=0; oldtown::begin(O);
    for(size_t hi=0;hi<M.houses.size();hi++){
        const auto& h=M.houses[hi]; if(isMonument(h)) continue; const int seed=int(hi)*7+3; Spec s=specOf(G,h,seed); const size_t fb=size_t(farBlock(h.c)); Geo&F=O.bFront[fb],&P=O.bPlain[fb];
        const int quarter=G.districtId(h.c.x,h.c.y)-20; const bool busy=(quarter>=1&&quarter<=4)||quarter==6||(quarter>=9&&quarter<=13); float base=1e9f; bool shop=false; for(int i=0;i<h.sides;i++){ const auto& w=M.sides[size_t(h.side0+i)]; const float2 m=(w.a+w.b)*.5f; if(w.street) base=std::min(base,M.height(m.x,m.y)+.15f); shop|=(w.street==1||(w.street&&busy))&&!w.hidden; } const bool old=h.nature==0&&h.near&&oldTownAt(h.c.x,h.c.y); std::vector<float> alley(size_t(h.sides),0.f); if(old) for(int i=0;i<h.sides;i++){ const auto& w=M.sides[size_t(h.side0+i)]; float wide=0; if(!w.hidden&&simd_distance(w.a,w.b)>1.6f&&oldtown::lane(G,w.a,w.b,wide)){ alley[size_t(i)]=wide; const float2 m=(w.a+w.b)*.5f; base=std::min(base,M.height(m.x,m.y)+.15f); } } if(base>1e8f) base=h.lo+.15f; base=std::min(base,h.top-2.3f);
        const float H=h.top-base; const int want=s.nf; s.gh=H<7?std::min(2.9f,H-.3f):shop?4.1f:3.3f; s.nf=want==0?0:std::max(H<4?0:1,int(roundf((H-s.gh-.4f)/3.05f))); if(h.floors>1&&abs(h.floors-1-s.nf)<=2&&(H-s.gh)/(h.floors-1)>2.5f) s.nf=h.floors-1; if(s.nf>0) s.fh=std::clamp((H-s.gh-.35f)/s.nf,2.5f,5.f); if(H<4) s.nf=0; if(!shop||h.use==2) s.gk=0; if(s.style==4) s.nf=std::max(1,int((H-1.5f)/11));
        const bool tiled=h.rise>0, palace=isNegresco(h); const float y1=palace?h.lo+19.2f:h.top+(tiled?0:.45f); if(palace){ s.gh=5.2f; s.nf=4; s.fh=3.35f; s.gk=0; negrescoRoof(M,h,O,y1); } const float cut=h.near?.42f:.30f; s.lit=cut;
        for(int i=0;i<h.sides;i++){
            const auto& w=M.sides[size_t(h.side0+i)]; if(w.hidden) continue; const float len=simd_distance(w.a,w.b); if(len<.25f) continue; const float3 a=v3(w.a.x,0,w.a.y),b=v3(w.b.x,0,w.b.y); Spec z=s; z.unit=std::clamp(int(roundf(6.4f/s.bay)),1,15); int bays=baysOf(len,z); if(len<2.1f){ z.nf=0; z.gk=0; bays=1; } else if(len<9){ bays=std::max(1,int(roundf(len/s.bay))); z.unit=std::clamp(bays,1,15); }
            const float y0=std::min(w.low,base-.3f)<h.lo-.5f?std::min(h.lo-1.f,base-1.f):w.low; const int rh=rossettiHouse(h); const bool onPlace=rh&&len>3&&ontoRossetti(w.a,w.b); const float lw=alley[size_t(i)]; const bool lshop=lw>2.8f&&!rh&&len>4.5f&&len<30&&h.use!=2&&h01(seed+i,41)<.3f; if(lshop) z.gk=1; const bool front=(lshop||onPlace||((w.street==1||(w.street&&busy))&&len>4&&h.use!=2))&&z.gk>0; if(!front) z.gk=0;
            wall(F,a,b,y0,y1,base,bays,z,front);
            if(onPlace) rossettiDress(O,O.bPlain[size_t(nearBlock((w.a+w.b)*.5f))],a,b,base,y1,z,bays,rh,!(w.street&&len>3.4f&&h.near));
            if((w.street||lw>0)&&len>(lw>0?2.f:3.4f)&&h.near&&!isBarWall(G,h.side0+i)&&!garageAt((w.a+w.b)*.5f)){ const size_t nb=size_t(nearBlock((w.a+w.b)*.5f)); const float3 out_=v3(b.z-a.z,0,a.x-b.x); const bool sea=onSeaFront(h.c)&&normalize(out_).z<-.6f;
                if(palace){ frontage(O.bPlain[nb],a,b,base,y1,z,bays,false,false); negrescoFront(O.bPlain[nb],a,b,base,y1,z,bays); negrescoDress(O.bPlain[nb],a,b,base,y1,z,bays); } else frontage(O.bPlain[nb],a,b,base,y1,z,bays,front||(lw>0&&h01(seed+i,43)<.55f),sea);
                if(lw>0&&!onPlace) oldtown::dress(G,O,O.bPlain[nb],O.bNeon[nb],w.a,w.b,base,y1,z,bays,lw,lshop?2:front?1:0,seed*31+i);
                if(sea&&!palace&&len>7&&h01(seed+i,11)<.45f) terraceOnSea(M,G,O.bPlain[nb],v3(a.x,base,a.z),v3(b.x,base,b.z),seed+i);
                if(lshop) shops++;          // a lane's shop is dressed by niceoldtown.h: no parasols nor hanging signs there
                else if(front&&!palace&&len>6.5f&&len<32&&h01(seed+i,5)<.52f){ float last=-99; const float2 m=(w.a+w.b)*.5f; const float3 t=normalize(b-a); shopfront(O.bPlain[nb],O.bNeon[nb],O.lamps,v3(m.x,base,m.y),v3(t.z,0,-t.x),len,z,h01(seed,6)<.62f,last,0,true); shops++; } }
        }
        static const u8x4 TILES[8]={{172,98,68,255},{182,112,78,255},{156,84,60,255},{178,124,92,255},{164,104,80,255},{188,118,80,255},{144,92,72,255},{176,136,108,255}}; const int clay=int(h01(seed*5+1,seed*3+7)*7.99f); const u8x4 col=tiled?TILES[clay]:!h.near?TILES[clay]:h01(seed,9)<.5f?u8x4{150,144,136,255}:u8x4{168,158,146,255}; const u8x4 mr={0,214,0,uint8_t(tiled||!h.near?161:0)};          // 161: clay tiles, see mesh_fs
        if(!palace) for(size_t k=0;k+2<h.tri.size();k+=3){ float3 v[3]; for(int j=0;j<3;j++){ const auto q=h.tri[k+size_t(j)]; v[j]=v3(h.roof[q].x,h.top+(tiled&&h.up[q]?h.rise:0),h.roof[q].y); } float3 n=cross(v[1]-v[0],v[2]-v[0]); const float l=length(n); if(l<1e-5f) continue; n/=n.y<0?-l:l; const uint32_t o=uint32_t(P.v.size()); for(auto&p:v){ Vtx x={}; x.p={p.x,p.y,p.z}; x.n={n.x,n.y,n.z}; x.col=col; x.mr=mr; P.v.push_back(x); } for(uint32_t j=0;j<3;j++) P.i.push_back(o+j); }
    }
    printf("nice: %d houses, %d shop fronts\n",int(M.houses.size()),shops);
    printf("nice: old town, %d walls dressed, %d bougainvillea, %d pots, %d café tables, %zu lantern lights\n",oldtown::count[0],oldtown::count[1],oldtown::count[2],oldtown::count[3],oldtown::lit.size());
}
// trees are drawn many at a time; three shapes each, by distance
static void blob(Geo&g,float3 c,float rx,float ry,int seg,int rows,u8x4 col,int seed){
    const uint32_t k=uint32_t(g.v.size()); for(int j=0;j<=rows;j++) for(int i=0;i<=seg;i++){ const float a=6.2831853f*(i%seg)/seg,b=3.14159265f*j/rows,w=.84f+.32f*h01(seed+(i%seg)*7,j*13+seed); const float3 n=v3(cosf(a)*sinf(b),cosf(b),sinf(a)*sinf(b)); Vtx v={}; v.p={c.x+n.x*rx*w,c.y+n.y*ry*w,c.z+n.z*rx*w}; v.n={n.x,n.y,n.z}; const float q=.62f+.42f*(n.y*.5f+.5f)+.16f*(h01(i%seg+seed,j)-.5f); v.col={uint8_t(col.x*q),uint8_t(col.y*q),uint8_t(col.z*q),255}; v.mr={0,226,0,0}; g.v.push_back(v); }
    for(int j=0;j<rows;j++) for(int i=0;i<seg;i++){ const uint32_t a=k+uint32_t(j*(seg+1)+i),b=a+uint32_t(seg)+1; for(uint32_t q:{a,a+1,b,a+1,b+1,b}) g.i.push_back(q); }
}
// one clump of foliage: cards with a spray of leaves on each, all through the clump, darker towards its inside. mid = middle of the whole crown, for light that goes round it softly
static void sprays(Geo&g,float3 c,float rx,float ry,int n,float size,u8x4 col,int seed,float3 mid){
    for(int i=0;i<n;i++){ const float y=1-2*(i+.5f)/n,a=i*2.39996f+seed,r=sqrtf(std::max(0.f,1-y*y)),k=.50f+.52f*sqrtf(h01(seed+i,3)); const float3 d=v3(cosf(a)*r,y,sinf(a)*r),p=c+v3(d.x*rx*k,d.y*ry*k,d.z*rx*k);
        const float3 face=normalize(d+v3(h01(i,seed+5)-.5f,h01(i,seed+6)-.3f,h01(i,seed+7)-.5f)*1.5f), t=fabsf(face.y)<.9f?v3(0,1,0):v3(1,0,0), e1=normalize(cross(t,face)), e2=cross(face,e1); const float w=6.2831853f*h01(i,seed+8), s=size*(.75f+.5f*h01(i,seed+9))*.5f; const float3 b=(e1*cosf(w)+e2*sinf(w))*s, u=(e2*cosf(w)-e1*sinf(w))*s;
        const float q=(.46f+.58f*sstep(.50f,1.0f,k))*(.80f+.24f*(d.y*.5f+.5f))*(.84f+.32f*h01(i,seed+10)); const float3 nn=normalize(normalize(p-mid)*.7f+d*.45f+v3(0,.30f,0)); const u8x4 cc={uint8_t(std::min(255.f,col.x*q)),uint8_t(std::min(255.f,col.y*q)),uint8_t(std::min(255.f,col.z*q)),255};
        const uint32_t o=uint32_t(g.v.size()); const float3 e[4]={p-b-u,p+b-u,p-b+u,p+b+u}; for(int j=0;j<4;j++){ Vtx v={}; v.p={e[j].x,e[j].y,e[j].z}; v.uv={float(j&1),float(j>>1)}; v.n={nn.x,nn.y,nn.z}; v.col=cc; v.mr={0,186,0,0}; g.v.push_back(v); } for(uint32_t j:{0u,1u,2u,1u,3u,2u}) g.i.push_back(o+j); }
}
// trunk, boughs and crown of a tree: n clumps in a spiral, out = how far from the middle, lift = how much higher every third one sits
static void leafyTree(Grown&T,int l,float foot,float3 bend,float3 top,float thick,u8x4 bark,u8x4 green,int n,float out,float3 clump,float lift,int seed){
    static const int CARDS[3]={120,46,13}; static const float SIZE[3]={.74f,1.15f,1.95f}; const u8x4 rough={0,230,0,0}; Geo&wood=T.lod[l]; tube(wood,{v3(0,-.4f,0),bend,top},thick,thick*.6f,l==0?9:l==1?5:4,bark,rough); const float3 mid=v3(0,clump.y+lift*.6f,0);
    for(int i=0;i<n;i++){ const float a=i*2.4f; const float3 c=v3(cosf(a)*out,clump.y+lift*(i%3),sinf(a)*out); if(l<2) tube(wood,{v3(bend.x*.8f,foot+.15f*(i%3),bend.z*.8f),(c+v3(0,foot,0))*.5f+v3(c.x*.12f,-.1f,c.z*.12f),c},thick*.42f,thick*.14f,l?3:5,bark,rough); sprays(T.leaf[l],c,clump.x,clump.z,CARDS[l],SIZE[l]*clump.x/2,green,seed+i*31,mid); }
}
static size_t palmKind=0;                                  // which of the grown kinds is the palm, for those planted later
// Is the tree in the way of the view which opens a mission (see nicevues.h)? A wedge from the camera: wide = half width at the camera, open = how fast it widens.
static bool inSight(float x,float z){ static const struct { float2 from,to; float reach,wide,open; } V[3]={{{385,-226},{500,-180},75,7,.35f},{{1165,173},{1122,205},48,5,.3f},{{-998,425},{-976,525},100,7,.06f}};          // the water mirror (mission 9), Place Garibaldi (10), the cathedral (14)
    for(const auto&v:V){ const float2 d=simd_normalize(v.to-v.from),p=simd_make_float2(x,z)-v.from; const float s=simd_dot(p,d); if(s>-3&&s<v.reach&&fabsf(p.x*d.y-p.y*d.x)<v.wide+std::max(0.f,s)*v.open) return true; } return false; }
static void plants(const CityGrid& G,CityGeo& O){
    const size_t g0=O.grown.size(); O.grown.resize(g0+4); auto*tree=&O.grown[g0]; palmKind=g0+2;
    for(int l=0;l<3;l++){ leafyTree(tree[0],l,2.5f,v3(.1f,2.2f,0),v3(0,4,.1f),.20f,{92,78,64,255},{86,106,54,255},5,1.25f,v3(1.9f,4.5f,1.6f),.75f,1);
        leafyTree(tree[1],l,4.6f,v3(.25f,4,0),v3(0,7.4f,.1f),.24f,{100,78,60,255},{58,82,42,255},6,2.0f,v3(2.2f,7.5f,1.0f),.38f,5);
        leafyTree(tree[3],l,3.3f,v3(.05f,3.2f,0),v3(0,5.6f,.1f),.23f,{156,146,122,255},{98,118,58,255},7,1.5f,v3(2.1f,6.1f,1.8f),.9f,9);
        palmTree(tree[2].lod[l],l); }
    const float U[4][3]={{28,84,420},{32,96,520},{28,100,700},{34,104,520}}; for(int k=0;k<4;k++) for(int l=0;l<3;l++) tree[k].upto[l]=U[k][l];
    std::vector<float2> shown; for(size_t i=0;i<G.real->trees.size();i++){ const auto&t=G.real->trees[i]; if(t.kind<0||t.kind>3) continue;
        if(underRoad(G,t.x,t.z,11)){ auto&gone=const_cast<NiceMap::Tree&>(t); gone.kind=-1; gone.x=1e9f; continue; }          // not drawn under a viaduct: nothing to run into either
        if(green::taken(t.x,t.z)||hypotf(t.x-1135.f,t.z-196.f)<13.f||hypotf(t.x-143.5f,t.z+384.f)<17.f||hypotf(t.x-89.9f,t.z+397.2f)<8.f||inSight(t.x,t.z)){ auto&gone=const_cast<NiceMap::Tree&>(t); gone.kind=-1; gone.x=1e9f; continue; }          // room for the water, the paths and the sculptures
        if(t.kind==2&&seaSide(*G.real,t.x,t.z)){ auto&gone=const_cast<NiceMap::Tree&>(t); gone.kind=-1; gone.x=1e9f; continue; }          // none on the sea side: its trunk must not stop anyone either
        if(t.kind==2){ int e=0; if(G.distToStreet(t.x,t.z,nullptr,&e)<12&&h01(int(i),75)<.6f){ static const float3 SHOW[4]={v3(.52f,.09f,.25f),v3(.05f,.50f,.90f),v3(.26f,.11f,.66f),v3(.05f,.80f,.45f)};          // coloured light in the crowns of the palms along the streets, one colour for every 90 m
            const float3 p=v3(t.x,G.elevation(t.x,t.z)+5.f,t.z); bool lit=false; for(const auto&q:shown) lit|=hypotf(q.x-t.x,q.y-t.z)<11; if(!lit) shown.push_back(simd_make_float2(t.x,t.z));          // one lit crown in a clump: several lights on the same ground burn it out
            if(!lit) O.lamps.push_back({make_float4(p+v3(1.5f,0,.8f),13),make_float4(SHOW[int(h01(int(floorf(t.x/90)),int(floorf(t.z/90))+9)*3.99f)]*230,0),make_float4(0,1,0,-1)}); } } const float r=h01(int(i),71),s=t.kind==2?.84f+.36f*r:t.kind==3?.82f+.3f*r:.62f+.72f*r; tree[t.kind].at.push_back({simd_make_float4(t.x,G.elevation(t.x,t.z)+.1f,t.z,s),simd_make_float4(h01(int(i),72)*6.2831853f,0,0,r)}); }
}
#include "nicesights.h"
#include "nicemonuments.h"
#include "nicepaillon.h"
#include "nicebridges.h"
#include "nicerossetti.h"
#include "niceoldtown.h"
#include "nicechateaudraw.h"
#include "nicestairsdraw.h"
#include "niceport.h"
#include "nicefront.h"
#include "nicecentre.h"
#include "nicecoast.h"
#include "nicesummits.h"
#include "nicefastdecor.h"
static bool byThePort(float2 p){ return p.x>1300&&p.y>-520&&port::away(p)<95.f; }
}
#include "garagefront.h"
namespace nicetown {
static void build(const CityGrid& G,CityGeo& O){
    const size_t n=size_t(FAR_N*FAR_W+NEAR_N*NEAR_W); O.bPlain.assign(n,{}); O.bFront.assign(n,{}); O.bNeon.assign(n,{}); O.bReach.assign(n,1e9f); for(size_t i=size_t(FAR_N*FAR_W);i<n;i++) O.bReach[i]=300.f; for(int z=0;z<int((2048+4096)/FAR_M);z++) for(int x=int((2560+4096)/FAR_M);x<int((5376+4096)/FAR_M);x++) O.bReach[size_t(z*FAR_W+x)]=3600.f;          // the corniche lies behind Mont Boron, seen from the town
    cityPoisOf("nice"); garages(G,O);          // the four garages, on the walls their places stand in front of
    houses(G,O); lampsAlong(G,O); signals(G,O); barriersAt(G,O); plants(G,O); promenade(G,O); strollers(G,O); figures(G,O); monuments(G,O); summits::build(G,O); green::build(G,O); rossettiSquare(G,O); fastRoads(G,O); barFronts(G,O); hillTop(G,O); hillStairs(G,O); harbour(G,O); rauba(G,O); beaches(G,O); centre::market(G,O); centre::show(G,O); centre::garibaldi(G,O); centre::mamac(G,O); centre::carousel(G,O); centre::theatre(G,O); fast::avenue(G,O); fast::garden(G,O); fast::gantries(G,O); fast::parvis(G,O); coast::roadside(G,O); coast::canopy(G,O); coast::beyond(G,O); coast::anchorages(G,O); coast::villa(G,O);
    size_t a=0,b=0; for(size_t i=0;i<n;i++) (i<size_t(FAR_N*FAR_W)?a:b)+=(O.bPlain[i].i.size()+O.bFront[i].i.size()+O.bNeon[i].i.size())/3; printf("nice: %zu k triangles of walls and roofs, %zu k of details, %zu lamps, %zu trees\n",a/1000,b/1000,O.lamps.size(),G.real->trees.size());
}
}
