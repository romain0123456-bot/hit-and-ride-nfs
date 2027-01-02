// The landmarks of Nice, built by hand where the generic house would stand. Footprints, axes and places come from IGN
// (BD TOPO and aerial pictures); shapes, colours and ornament are ours. Included by nicecity.h, inside namespace nicetown.
#pragma once

// IGN houses that one of the landmarks replaces, known by where they stand
static bool isMonument(const NiceMap::House& h){
    static const float AT[][2]={{-976.3f,539.1f},{-33.6f,465.1f},{-.5f,482.1f},{774.9f,-206.4f},{809.5f,-195.f},{531.8f,-383.9f},{-228.9f,-411.6f},{-242.1f,-439.7f},{-276.2f,640.3f},{1056.3f,418.5f},{89.9f,-397.2f},{142.9f,-380.f},{5024.4f,-268.4f},
        {2752.69f,259.45f},{749.19f,2330.59f},{2664.99f,3158.43f},{2770.48f,2852.93f},{2732.6f,2975.21f}};
    for(const auto& a:AT) if(fabsf(h.c.x-a[0])<2.f&&fabsf(h.c.y-a[1])<2.f) return true;
    return false;
}

namespace mon {
// materials. Surface 154 is a window: dark glass by day, its colour glows after dusk. Surface 155 is floodlit stone: lit from its foot at night.
static u8x4 STONE(int flood=10){ return {0,196,uint8_t(flood),155}; }
static u8x4 GLOW(int power){ return {0,40,uint8_t(power),154}; }
static u8x4 DIAL(int power){ return {0,120,uint8_t(power),159}; }          // the face of a clock: pale by day, lit after dusk
static u8x4 LAMP(int power){ return {0,40,uint8_t(power),255}; }
static const u8x4 TILE={0,178,8,155},GILT={235,64,10,155},BRONZE={190,110,6,155},ZINC={120,120,0,0},WATER={90,14,0,0},MATT={0,210,0,0};
static const u8x4 WARM={255,196,112,255},AMBER={255,158,66,255},COOL={196,224,255,255},IRON={40,42,48,255};
static const float TAU=6.2831853f;

// a stretch of wall seen from outside: u runs along it, y up from its foot, d out of it
struct Face {
    float3 o,t,n; float len;
    Face(float2 a,float2 b,float base){ const float2 d=b-a; len=simd_length(d); t=v3(d.x/len,0,d.y/len); n=v3(t.z,0,-t.x); o=v3(a.x,base,a.y); }
    float3 P(float u,float y,float d=0) const { return o+t*u+v3(0,y,0)+n*d; }
    float yaw() const { return yawOf(t); }
};
static u8x4 shade(u8x4 c){ return {uint8_t(c.x*3/5),uint8_t(c.y*3/5),uint8_t(c.z*3/5),c.w}; }
static void rect(Geo&g,const Face&f,float u0,float u1,float y0,float y1,float d,u8x4 col,u8x4 mr){ quad(g,f.P(u0,y0,d),f.P(u1,y0,d),f.P(u0,y1,d),f.P(u1,y1,d),col,mr); }
static void slab(Geo&g,const Face&f,float u0,float u1,float y0,float y1,float depth,u8x4 col,u8x4 mr,float d=0){ box(g,f.P((u0+u1)*.5f,(y0+y1)*.5f,d+depth*.5f-.04f),v3(u1-u0,y1-y0,depth),f.yaw(),col,mr); }
static void tri(Geo&g,float3 a,float3 b,float3 c,u8x4 col,u8x4 mr){ quad(g,a,b,c,c,col,mr); }
// the two hands of a clock, turned to the hour of the game by the shader (surface 158): r = radius of the dial
static void clockHands(Geo&g,const Face&f,float u,float y,float d,float r){
    for(int k=0;k<12;k++){ const float q=TAU*k/12,w=r*(k%3?.022f:.04f); auto at=[&](float side,float out){ return f.P(u+cosf(q)*out-sinf(q)*side,y+sinf(q)*out+cosf(q)*side,d-.03f); }; quad(g,at(-w,r*.80f),at(-w,r*.95f),at(w,r*.80f),at(w,r*.95f),IRON,MATT); }
    for(int minute:{0,1}){ const float w=r*(minute?.045f:.07f),l=r*(minute?.86f:.56f),back=-r*.14f,out=d+.02f*minute; const size_t from=g.v.size(); rect(g,f,u-w,u+w,y+back,y+l,out,IRON,{0,210,0,158});
        for(size_t k=from;k<g.v.size();k++){ auto&v=g.v[k]; const float3 q=v3(v.p.x,v.p.y,v.p.z)-f.P(u,y,out); v.uv={100.f*minute-simd_dot(q,f.t),q.y}; const float3 mid=f.P(u,y,out); v.p={mid.x,mid.y,mid.z}; } }
}
// an opening with a round head (or a pointed one): from y up to y+h
static void arch(Geo&g,const Face&f,float u,float y,float w,float h,float d,u8x4 col,u8x4 mr,bool pointed=false){
    const float r=w*.5f,rise=pointed?w*.86f:r,s=y+h-rise; rect(g,f,u-r,u+r,y,s,d,col,mr);
    const int K=5; for(int side:{-1,1}) for(int i=0;i<K;i++){ const float a=i/float(K),b=(i+1)/float(K);
        auto at=[&](float q){ const float x=pointed?r*(1-q*q):r*cosf(q*1.5707963f),up=pointed?rise*q:rise*sinf(q*1.5707963f); return f.P(u+side*x,s+up,d); };
        tri(g,f.P(u,s,d),at(a),at(b),col,mr); }
}
// the moulding round the head of such an opening
static void archRing(Geo&g,const Face&f,float u,float spring,float r,float thick,float d,u8x4 col,u8x4 mr,bool pointed=false){
    const int K=10; const float rise=pointed?r*1.72f:r;
    auto at=[&](float q,float grow){ const float side=q<.5f?-1.f:1.f,v=1-fabsf(q*2-1); const float x=pointed?(r+grow)*(1-v*v):(r+grow)*cosf(v*1.5707963f),up=pointed?(rise+grow*1.4f)*v:(rise+grow)*sinf(v*1.5707963f); return f.P(u+side*x,spring+up,d); };
    for(int i=0;i<K;i++){ const float a=i/float(K),b=(i+1)/float(K); quad(g,at(a,0),at(b,0),at(a,thick),at(b,thick),col,mr); }
}
// a window: frame, glass that lights up, bars
static void window(Geo&g,const Face&f,float u,float y,float w,float h,float d,u8x4 frame,u8x4 light,int power,bool pointed=false){
    const float rise=pointed?w*.86f:w*.5f; arch(g,f,u,y,w,h,d,light,GLOW(power),pointed);
    slab(g,f,u-w*.5f-.18f,u-w*.5f,y,y+h-rise,.16f,frame,STONE(),d); slab(g,f,u+w*.5f,u+w*.5f+.18f,y,y+h-rise,.16f,frame,STONE(),d);
    slab(g,f,u-w*.5f-.26f,u+w*.5f+.26f,y-.22f,y,.24f,frame,STONE(),d); archRing(g,f,u,y+h-rise,w*.5f,.2f,d+.07f,frame,STONE(),pointed);
    rect(g,f,u-.035f,u+.035f,y,y+h-rise*.35f,d+.03f,IRON,MATT); rect(g,f,u-w*.5f,u+w*.5f,y+h-rise-.04f,y+h-rise+.04f,d+.03f,IRON,MATT);
}
static void column(Geo&g,float3 foot,float h,float r,u8x4 col,u8x4 mr,int seg=8){
    lathe(g,foot,{simd_make_float2(r*1.45f,0),simd_make_float2(r*1.45f,.28f),simd_make_float2(r*1.05f,.38f),simd_make_float2(r,h*.5f),simd_make_float2(r*.86f,h-.5f),simd_make_float2(r*1.1f,h-.36f),simd_make_float2(r*1.5f,h-.08f),simd_make_float2(r*1.5f,h),simd_make_float2(0,h)},seg,[&](int){ return col; },mr);
}
static void pediment(Geo&g,const Face&f,float u0,float u1,float y,float rise,float d,u8x4 col,u8x4 trim,int flood){
    const float m=(u0+u1)*.5f; tri(g,f.P(u0,y,d),f.P(u1,y,d),f.P(m,y+rise,d),col,STONE(flood));
    for(float a:{u0,u1}){ quad(g,f.P(a,y,d+.35f),f.P(m,y+rise,d+.35f),f.P(a,y+.45f,d+.35f),f.P(m,y+rise+.45f,d+.35f),trim,STONE(flood+4)); quad(g,f.P(a,y+.45f,d+.35f),f.P(m,y+rise+.45f,d+.35f),f.P(a,y+.45f,d-.1f),f.P(m,y+rise+.45f,d-.1f),trim,STONE(flood)); }
    slab(g,f,u0,u1,y-.35f,y,.45f,trim,STONE(flood+4),d);
}
// a round window with spokes
static void rose(Geo&g,const Face&f,float u,float y,float r,float d,u8x4 frame,int flood){
    static const u8x4 PANE[3]={{255,120,80,255},{90,140,255,255},{255,206,110,255}}; const int K=24;
    for(int i=0;i<K;i++){ const float a=TAU*i/K,b=TAU*(i+1)/K; auto at=[&](float q,float s,float dd){ return f.P(u+cosf(q)*s,y+sinf(q)*s,dd); };
        quad(g,at(a,0,d),at(b,0,d),at(a,r*.45f,d),at(b,r*.45f,d),PANE[(i/2)%3],GLOW(34)); quad(g,at(a,r*.45f,d),at(b,r*.45f,d),at(a,r,d),at(b,r,d),PANE[(i/2+1)%3],GLOW(30));
        quad(g,at(a,r,d+.25f),at(b,r,d+.25f),at(a,r*1.17f,d+.25f),at(b,r*1.17f,d+.25f),frame,STONE(flood+4)); quad(g,at(a,r*.43f,d+.1f),at(b,r*.43f,d+.1f),at(a,r*.52f,d+.1f),at(b,r*.52f,d+.1f),frame,STONE(flood));
        if(i%2==0) quad(g,at(a-.02f,r*.5f,d+.1f),at(a+.02f,r*.5f,d+.1f),at(a-.012f,r,d+.1f),at(a+.012f,r,d+.1f),frame,STONE(flood)); }
}
// the walls of an IGN footprint and its flat roof
static void shell(Geo&g,const NiceMap& M,const NiceMap::House& h,float y0,float y1,float base,u8x4 col,u8x4 mr,u8x4 roof,bool lid=true){
    for(int i=0;i<h.sides;i++){ const auto&w=M.sides[size_t(h.side0+i)]; if(simd_distance(w.a,w.b)<.2f) continue; const Face f(w.a,w.b,base); rect(g,f,0,f.len,y0-base,y1-base,0,col,mr); }
    if(!lid) return; for(size_t k=0;k+2<h.tri.size();k+=3){ float3 v[3]; for(int j=0;j<3;j++){ const float2 q=h.roof[h.tri[k+size_t(j)]]; v[j]=v3(q.x,y1,q.y); } tri(g,v[0],v[1],v[2],roof,MATT); }
}
static void ring(Geo&g,const NiceMap& M,const NiceMap::House& h,float base,float y,float height,float depth,u8x4 col,int flood){
    for(int i=0;i<h.sides;i++){ const auto&w=M.sides[size_t(h.side0+i)]; if(simd_distance(w.a,w.b)<1.f) continue; const Face f(w.a,w.b,base); slab(g,f,-depth*.4f,f.len+depth*.4f,y,y+height,depth,col,STONE(flood)); }
}
// a dome: rx across, h high, in two colours of ribs
static void dome(Geo&g,float3 c,float r,float h,int seg,u8x4 a,u8x4 b,u8x4 mr){
    std::vector<float2> p; for(int i=0;i<=8;i++){ const float q=1.5707963f*i/8; p.push_back(simd_make_float2(std::max(.04f,r*cosf(q)),h*sinf(q))); }
    for(int k=0;k<seg;k++) for(size_t i=0;i+1<p.size();i++){ const float u=TAU*k/seg,v=TAU*(k+1)/seg; auto at=[&](float q,size_t j){ return c+v3(cosf(q)*p[j].x,p[j].y,sinf(q)*p[j].x); }; quad(g,at(u,i),at(v,i),at(u,i+1),at(v,i+1),(k&1)?a:b,mr); }
}
static void onion(Geo&g,float3 c,float r,float h,int seg,u8x4 a,u8x4 b){
    const float2 p[]={{.70f,0},{.90f,.09f},{1.f,.22f},{.98f,.34f},{.84f,.47f},{.58f,.60f},{.34f,.71f},{.18f,.81f},{.08f,.90f},{.015f,1.f}}; const int n=10;
    for(int k=0;k<seg;k++) for(int i=0;i+1<n;i++){ const float u=TAU*k/seg,v=TAU*(k+1)/seg; auto at=[&](float q,int j){ return c+v3(cosf(q)*p[j].x*r,p[j].y*h,sinf(q)*p[j].x*r); }; quad(g,at(u,i),at(v,i),at(u,i+1),at(v,i+1),(k&1)?a:b,TILE); }
}
static void cross3(Geo&g,float3 foot,float3 arm,float h){ const u8x4 gold={255,200,88,255}; tube(g,{foot,foot+v3(0,h,0)},h*.035f,h*.03f,5,gold,GILT); for(auto q:{std::pair<float,float>{.72f,.30f},{.88f,.16f},{.40f,.18f}}) tube(g,{foot+v3(0,h*q.first,0)-arm*(h*q.second),foot+v3(0,h*q.first,0)+arm*(h*q.second)},h*.028f,h*.028f,4,gold,GILT);
    lathe(g,foot-v3(0,h*.12f,0),{simd_make_float2(.02f,0),simd_make_float2(h*.13f,h*.08f),simd_make_float2(h*.13f,h*.14f),simd_make_float2(.02f,h*.2f)},8,[&](int){ return gold; },GILT); }
// a prism with n flat sides, each given as a wall to decorate
static void drum(Geo&g,float3 c,float r,float h,int n,float turn,u8x4 col,int flood,const std::function<void(const Face&,int)>&each){
    for(int i=0;i<n;i++){ const float a=turn+TAU*i/n,b=turn+TAU*(i+1)/n; const float2 A=simd_make_float2(c.x+cosf(a)*r,c.z+sinf(a)*r),B=simd_make_float2(c.x+cosf(b)*r,c.z+sinf(b)*r); const Face f(A,B,c.y); rect(g,f,0,f.len,0,h,0,col,STONE(flood)); if(each) each(f,i); }
}
// a person in stone or bronze, h tall
static void figure(Geo&g,float3 foot,float h,float yaw,u8x4 col,u8x4 mr){
    const float3 f=v3(sinf(yaw),0,cosf(yaw)),r=v3(f.z,0,-f.x),up=v3(0,1,0); const float k=h/1.8f;
    for(float s:{-1.f,1.f}) tube(g,{foot+r*(s*.13f*k),foot+up*(.9f*k)+r*(s*.1f*k)},.09f*k,.12f*k,5,col,mr);
    tube(g,{foot+up*(.86f*k),foot+up*(1.15f*k),foot+up*(1.48f*k)},.17f*k,.22f*k,6,col,mr);
    lathe(g,foot+up*(1.5f*k),{simd_make_float2(.02f,0),simd_make_float2(.12f*k,.09f*k),simd_make_float2(.12f*k,.2f*k),simd_make_float2(.02f,.3f*k)},6,[&](int){ return col; },mr);
    tube(g,{foot+up*(1.4f*k)+r*(.22f*k),foot+up*(1.75f*k)+r*(.42f*k)+f*(.2f*k),foot+up*(2.05f*k)+r*(.4f*k)+f*(.25f*k)},.075f*k,.05f*k,5,col,mr);
    tube(g,{foot+up*(1.4f*k)-r*(.22f*k),foot+up*(1.05f*k)-r*(.36f*k),foot+up*(.8f*k)-r*(.3f*k)+f*(.15f*k)},.075f*k,.05f*k,5,col,mr);
}
static void finish(Geo&g,size_t from,float base){ for(size_t i=from;i<g.v.size();i++) if(g.v[i].mr.w!=158) g.v[i].uv={0.f,std::max(0.f,g.v[i].p.y-base)}; }      // how high above its foot, for the floodlights
// the two meshes of a landmark: the shape seen from across town, and the ornament seen from close by
struct Pen { Geo&F; Geo&D; size_t f0,d0; float base;
    Pen(CityGeo&O,float2 c,float base):F(O.bPlain[size_t(farBlock(c))]),D(O.bPlain[size_t(nearBlock(c))]),f0(F.v.size()),d0(D.v.size()),base(base){}
    ~Pen(){ finish(F,f0,base); finish(D,d0,base); } };
static const NiceMap::House* houseAt(const NiceMap& M,float x,float z){ for(const auto&h:M.houses) if(fabsf(h.c.x-x)<2.f&&fabsf(h.c.y-z)<2.f) return &h; return nullptr; }

// ------------------------------------------------ 1. the Russian cathedral of Saint Nicholas: brick and pale stone, five green onion domes, gilt crosses
static void russian(const CityGrid& G,CityGeo& O){
    const NiceMap& M=*G.real; const auto*h=houseAt(M,-976.3f,539.1f); if(!h) return; const float base=G.elevation(-976.f,539.f); Pen p(O,h->c,base); Geo&F=p.F,&D=p.D;
    const u8x4 brick={204,126,94,255},stone={236,224,200,255},green={52,150,130,255},dark={34,112,100,255},tile={178,86,58,255};
    const float3 e=v3(.866f,0,.5f),s=v3(-.5f,0,.866f),up=v3(0,1,0),c=v3(-975.9f,base,534.7f); const float eave=11.5f;
    shell(F,M,*h,base-1.5f,base+eave,base,brick,STONE(9),tile); ring(F,M,*h,base,eave-.5f,.65f,.55f,stone,15); ring(D,M,*h,base,0,1.3f,.35f,stone,18); ring(D,M,*h,base,eave-2.1f,.22f,.3f,stone,14);
    for(int i=0;i<h->sides;i++){ const auto&w=M.sides[size_t(h->side0+i)]; const Face f(w.a,w.b,base); if(f.len<2.6f) continue;
        static const u8x4 MAJ[4]={{44,140,170,255},{232,180,60,255},{40,90,160,255},{70,160,110,255}}; for(float u=.25f,k=i;u<f.len-.5f;u+=.62f,k+=1) rect(D,f,u,u+.5f,eave-1.65f,eave-.75f,.06f,MAJ[int(k)&3],STONE(22));
        const int n=std::max(1,int(f.len/4.2f)); for(int k=0;k<n;k++){ const float u=f.len*(k+.5f)/n; window(D,f,u,2.4f,1.15f,3.4f,.08f,stone,WARM,22); if(f.len>5) window(D,f,u,7.0f,.8f,1.9f,.08f,stone,AMBER,20); }
        for(float u:{.3f,f.len-.3f}) slab(D,f,u-.3f,u+.3f,0,eave-.4f,.28f,stone,STONE(14)); }
    // the crossing: a square block that carries the drums, with its three rounded gables a side
    const float half=6.2f,top=eave+4.6f;
    for(int k=0;k<4;k++){ const float3 n=k==0?e:k==1?s:k==2?-e:-s,t=v3(-n.z,0,n.x); const float3 mid=c+n*half; const Face f(simd_make_float2(mid.x-t.x*half,mid.z-t.z*half),simd_make_float2(mid.x+t.x*half,mid.z+t.z*half),base);
        rect(F,f,0,half*2,eave-.5f,top,0,brick,STONE(12)); slab(F,f,-.2f,half*2+.2f,top-.35f,top,.4f,stone,STONE(16));
        for(int j=0;j<3;j++){ const float u=half*2*(j+.5f)/3,r=half/3-.15f; arch(F,f,u,top,r*2,r,0,brick,STONE(12)); archRing(F,f,u,top,r,.32f,.12f,stone,STONE(20)); window(D,f,u,eave+.9f,.85f,2.4f,.08f,stone,WARM,24); } }
    for(size_t i=0;i<4;i++){ const float3 a=c+(i==0?e+s:i==1?s-e:i==2?-e-s:e-s)*half+up*top,b=c+(i==0?s-e:i==1?-e-s:i==2?e-s:e+s)*half+up*top; tri(F,a,b,c+up*(top+2.2f),tile,TILE); }
    // the great dome
    const float3 d0=c+up*(top+.6f); drum(F,d0,3.7f,6.0f,12,.26f,brick,16,[&](const Face&f,int){ window(D,f,f.len*.5f,1.3f,.8f,3.2f,.08f,stone,WARM,30); slab(D,f,-.08f,.16f,0,6,.18f,stone,STONE(22)); });
    lathe(F,d0,{simd_make_float2(3.9f,5.7f),simd_make_float2(4.2f,6.1f),simd_make_float2(4.2f,6.5f),simd_make_float2(3.2f,6.7f)},20,[&](int){ return stone; },STONE(24));
    onion(F,d0+up*6.6f,4.5f,9.4f,20,green,dark); cross3(F,d0+up*16.1f,s,3.4f);
    // four smaller ones at the corners
    for(int i=0;i<4;i++){ const float3 q=c+(e*(i&1?1.f:-1.f)+s*(i&2?1.f:-1.f))*4.7f+up*(top-.2f); drum(F,q,1.45f,4.6f,8,.39f,stone,18,[&](const Face&f,int){ window(D,f,f.len*.5f,1.2f,.4f,2.3f,.06f,stone,WARM,30); });
        lathe(F,q,{simd_make_float2(1.5f,4.4f),simd_make_float2(1.75f,4.8f),simd_make_float2(1.25f,5.0f)},14,[&](int){ return stone; },STONE(22)); onion(F,q+up*4.9f,1.95f,4.4f,14,green,dark); cross3(F,q+up*9.4f,s,1.8f); }
    // the west front: the bell tower over the door, and a porch with a tent roof at either side
    const float3 bell=v3(-988.6f,base,529.6f); drum(F,bell,2.5f,17.f,8,.52f,brick,14,[&](const Face&f,int){ window(D,f,f.len*.5f,12.6f,.85f,3.0f,.08f,stone,AMBER,34); slab(D,f,0,f.len,11.4f,11.9f,.35f,stone,STONE(20)); slab(D,f,0,f.len,16.2f,16.9f,.4f,stone,STONE(22)); });
    lathe(F,bell,{simd_make_float2(2.75f,17.f),simd_make_float2(1.2f,19.4f),simd_make_float2(.9f,20.2f)},8,[&](int){ return dark; },TILE); drum(F,bell+up*20.f,.85f,1.6f,8,.52f,stone,24,nullptr); onion(F,bell+up*21.5f,1.3f,3.0f,12,{255,196,80,255},{232,170,60,255}); cross3(F,bell+up*24.4f,s,1.5f);
    for(float2 q:{simd_make_float2(-993.2f,537.9f),simd_make_float2(-984.4f,522.4f)}){ const float3 a=v3(q.x,base,q.y);
        for(int i=0;i<4;i++){ const float w=TAU*i/4+1.31f; column(F,a+v3(cosf(w),0,sinf(w))*2.1f,4.4f,.27f,stone,STONE(30),8); }
        drum(F,a+up*4.4f,2.5f,1.5f,4,1.31f,stone,26,[&](const Face&f,int){ arch(D,f,f.len*.5f,.1f,f.len*.8f,1.3f,.05f,brick,STONE(14)); });
        lathe(F,a+up*5.9f,{simd_make_float2(2.7f,0),simd_make_float2(.5f,5.2f)},4,[&](int){ return green; },TILE); onion(F,a+up*11.0f,.75f,1.7f,10,{255,196,80,255},{232,170,60,255}); cross3(F,a+up*12.6f,s,1.0f);
        box(D,a+up*3.6f,v3(.5f,.7f,.5f),0,WARM,LAMP(110)); }
}

// ------------------------------------------------ 2. the basilica of Notre-Dame: white Gothic front, two towers, the rose between them
static void notreDame(const CityGrid& G,CityGeo& O){
    const NiceMap& M=*G.real; const auto*h=houseAt(M,-33.6f,465.1f),*fr=houseAt(M,-.5f,482.1f); if(!h||!fr) return; const float base=G.elevation(0.f,482.f); Pen p(O,fr->c,base); Geo&F=p.F,&D=p.D;
    const u8x4 stone={230,222,204,255},pale={244,238,222,255},shade={204,194,176,255},tile={184,94,62,255},lead={150,92,82,255};
    const float3 e=v3(.905f,0,.427f),s=v3(-e.z,0,e.x),up=v3(0,1,0);
    const Face front(simd_make_float2(7.9f,473.5f),simd_make_float2(-.7f,491.7f),base); const float W=front.len,tw=6.2f,mid=W*.5f;
    // the nave behind, and its long tiled roof ending in a five-sided apse
    shell(F,M,*h,base-1.5f,base+12.4f,base,stone,STONE(8),shade); ring(F,M,*h,base,11.9f,.55f,.45f,pale,14);
    { const float3 r0=front.P(mid,0,-7.f),r1=r0-e*51.f; const float eave=12.4f,ridge=18.8f,half=9.6f;
        for(float k:{-1.f,1.f}){ quad(F,r0+s*(k*half)+up*eave,r1+s*(k*half)+up*eave,r0+up*ridge,r1+up*ridge,tile,TILE);
            const Face side(simd_make_float2(r0.x+s.x*k*half,r0.z+s.z*k*half),simd_make_float2(r1.x+s.x*k*half,r1.z+s.z*k*half),base);
            rect(F,side,0,side.len,11.f,eave,0,stone,STONE(10)); }
        tri(F,r0+s*half+up*eave,r0-s*half+up*eave,r0+up*ridge,stone,STONE(10));
        float3 last=r1+s*half; for(int i=1;i<=5;i++){ const float a=3.14159265f*i/5; const float3 q=r1+s*(cosf(a)*half)-e*(sinf(a)*half*.82f); tri(F,last+up*eave,q+up*eave,r1+up*ridge,tile,TILE); const Face f(simd_make_float2(last.x,last.z),simd_make_float2(q.x,q.z),base); rect(F,f,0,f.len,0,eave,0,stone,STONE(8)); window(D,f,f.len*.5f,3.6f,1.4f,6.6f,.1f,pale,{120,150,255,255},20,true); last=q; } }
    for(int i=0;i<h->sides;i++){ const auto&w=M.sides[size_t(h->side0+i)]; const Face f(w.a,w.b,base); if(f.len<9) continue; const int n=std::max(1,int(f.len/5.4f));
        static const u8x4 GLASS[3]={{255,170,96,255},{120,150,255,255},{255,110,110,255}};
        for(int k=0;k<n;k++){ const float u=f.len*(k+.5f)/n; window(D,f,u,2.6f,1.7f,7.4f,.08f,pale,GLASS[(i+k)%3],18,true); }
        for(int k=0;k<=n;k++){ const float u=std::clamp(f.len*k/n,.45f,f.len-.45f); slab(D,f,u-.4f,u+.4f,0,9.2f,1.0f,stone,STONE(12)); slab(D,f,u-.3f,u+.3f,9.2f,12.6f,.6f,stone,STONE(12)); pediment(D,f,u-.45f,u+.45f,12.9f,1.0f,.45f,pale,pale,14); } }
    // the middle of the front: great door, gallery, rose and gable
    rect(F,front,tw,W-tw,-1.5f,19.f,-.3f,stone,STONE(13)); pediment(F,front,tw-.2f,W-tw+.2f,19.f,5.4f,-.3f,stone,pale,14); cross3(F,front.P(mid,24.6f,-.1f),front.t,2.0f);
    arch(D,front,mid,0,4.6f,8.2f,-.18f,shade,STONE(22),true); for(int k=0;k<3;k++) archRing(D,front,mid,8.2f-4.6f*.86f,2.3f+k*.34f,.28f,-.1f+k*.14f,k&1?shade:pale,STONE(24),true);
    arch(D,front,mid,0,3.0f,5.6f,-.1f,{96,60,40,255},STONE(5),true); rect(D,front,mid-.05f,mid+.05f,0,3.4f,0,IRON,MATT);
    pediment(D,front,mid-3.0f,mid+3.0f,8.4f,2.6f,0,pale,pale,22);
    slab(D,front,tw,W-tw,11.0f,11.45f,.6f,pale,STONE(20),-.3f); for(float u=tw+.35f;u<W-tw-.2f;u+=.7f) slab(D,front,u-.09f,u+.09f,11.45f,12.4f,.16f,pale,STONE(20),.05f); slab(D,front,tw,W-tw,12.4f,12.65f,.35f,pale,STONE(22),-.1f);
    rose(F,front,mid,15.6f,2.55f,-.16f,pale,16);
    // the two towers
    for(int k=0;k<2;k++){ const float u0=k?W-tw:0,um=u0+tw*.5f; const float3 c=front.P(um,0,-tw*.5f);
        const float3 q[4]={front.P(u0,0,.35f),front.P(u0+tw,0,.35f),front.P(u0+tw,0,-tw),front.P(u0,0,-tw)};
        for(int i=0;i<4;i++){ const float3 a=q[i],b=q[(i+1)%4]; const Face f(simd_make_float2(a.x,a.z),simd_make_float2(b.x,b.z),base); rect(F,f,0,f.len,-1.5f,22.f,0,stone,STONE(13));
            for(float y:{10.4f,17.0f,21.6f}) slab(D,f,-.15f,f.len+.15f,y,y+.42f,.4f,pale,STONE(20));
            for(float a2:{.3f,f.len-.3f}){ slab(D,f,a2-.34f,a2+.34f,0,21.6f,.34f,pale,STONE(13)); }
            if(i==2) continue; if(i==0){ window(D,f,f.len*.5f,11.4f,1.2f,5.0f,.1f,pale,WARM,20,true); arch(D,f,f.len*.5f,0,3.1f,6.0f,.06f,shade,STONE(20),true); arch(D,f,f.len*.5f,0,2.1f,4.4f,.12f,{96,60,40,255},STONE(5),true); archRing(D,f,f.len*.5f,6.0f-3.1f*.86f,1.55f,.3f,.16f,pale,STONE(24),true); pediment(D,f,f.len*.5f-2.1f,f.len*.5f+2.1f,6.2f,2.0f,.14f,pale,pale,22); } else window(D,f,f.len*.5f,4.0f,1.2f,5.4f,.1f,pale,WARM,16,true);
            for(float a2:{f.len*.5f-.8f,f.len*.5f+.8f}) window(D,f,a2,17.8f,.75f,3.4f,.08f,pale,AMBER,40,true); }
        // the octagon on top, open to the sky, with its pinnacles
        const float3 oc=v3(c.x,base+22.f,c.z); drum(F,oc,3.0f,6.6f,8,.39f+atan2f(e.z,e.x),stone,22,[&](const Face&f,int){ window(D,f,f.len*.5f,.9f,.95f,4.4f,.07f,pale,AMBER,55,true); slab(D,f,-.1f,f.len+.1f,6.0f,6.6f,.45f,pale,STONE(30)); });
        for(int i=0;i<8;i++){ const float a=.39f+atan2f(e.z,e.x)+TAU*i/8; const float3 q2=oc+v3(cosf(a)*3.15f,6.6f,sinf(a)*3.15f); lathe(F,q2,{simd_make_float2(.24f,0),simd_make_float2(.22f,.7f),simd_make_float2(.4f,.8f),simd_make_float2(.02f,2.4f)},4,[&](int){ return pale; },STONE(26)); }
        lathe(F,oc+up*6.6f,{simd_make_float2(2.75f,0),simd_make_float2(1.4f,1.5f),simd_make_float2(.15f,2.1f)},8,[&](int){ return lead; },TILE); tube(F,{oc+up*8.6f,oc+up*10.4f},.1f,.04f,5,pale,STONE(30)); }
}

// capitals drawn with straight strokes, on a wall: each letter in a box 2 wide and 4 high, x0 y0 x1 y1. Centred on u, y = foot of the line
static void letters(Geo&g,const Face&f,float u,float y,float high,float d,const char*text,u8x4 col,u8x4 mr){
    auto of=[](char c)->const char*{ switch(c){ case 'A': return "0003 0314 1423 2320 0222"; case 'E': return "0400 0020 0212 0424"; case 'G': return "2314 1403 0301 0110 1021 2122 2212"; case 'H': return "0004 2024 0222"; case 'I': return "1014"; case 'M': return "0004 0412 1224 2420"; case 'N': return "0004 0420 2024";
        case 'O': return "1403 0301 0110 1021 2123 2314"; case 'P': return "0004 0414 1423 2312 1202"; case 'R': return "0004 0414 1423 2312 1202 1220"; case 'S': return "2314 1403 0312 1221 2110 1001"; case 'T': return "1014 0424"; case 'V': return "0410 1024";
        case '1': return "1014 1403"; case '4': return "1410 0402 0222"; case '8': return "0020 2024 2404 0400 0222"; case '9': return "2420 2404 0402 0222 2000"; case '.': return "1011"; } return ""; };
    const float wide=high*.52f,gap=high*.26f,t=high*.13f; float len=-gap; for(const char*p=text;*p;p++) len+=wide+gap; float x=u-len*.5f;
    for(const char*p=text;*p;p++,x+=wide+gap) for(const char*q=of(*p);q[0];q+=q[4]?5:4){
        const float2 a=simd_make_float2(x+(q[0]-'0')*wide*.5f,y+(q[1]-'0')*high*.25f),b=simd_make_float2(x+(q[2]-'0')*wide*.5f,y+(q[3]-'0')*high*.25f),e=simd_normalize(b-a)*(t*.5f),n=simd_make_float2(-e.y,e.x);
        quad(g,f.P(a.x-e.x-n.x,a.y-e.y-n.y,d),f.P(b.x+e.x-n.x,b.y+e.y-n.y,d),f.P(a.x-e.x+n.x,a.y-e.y+n.y,d),f.P(b.x+e.x+n.x,b.y+e.y+n.y,d),col,mr); }
}
// ------------------------------------------------ 3. Sainte-Réparate, the cathedral of the old town: Baroque front, tiled dome, bell tower
static void reparate(const CityGrid& G,CityGeo& O){
    const NiceMap& M=*G.real; const auto*h=houseAt(M,774.9f,-206.4f),*bt=houseAt(M,809.5f,-195.f); if(!h||!bt) return; const float base=G.elevation(810.f,-212.f); Pen p(O,h->c,base); Geo&F=p.F,&D=p.D;
    const u8x4 ochre={214,196,134,255},cream={244,232,204,255},rose_={196,180,132,255},tile={180,88,58,255},glazeY={232,184,64,255},glazeG={56,128,88,255},marble={238,234,224,255},door={134,80,46,255},panel={112,64,36,255},black={34,36,46,255},gold={240,196,92,255},ashlar={224,216,196,255},joint={168,160,144,255},yellow={222,170,96,255};
    const float3 up=v3(0,1,0);
    shell(F,M,*h,base-1.5f,base+11.8f,base,ochre,STONE(5),tile); ring(F,M,*h,base,11.3f,.5f,.4f,cream,10);
    const Face f(simd_make_float2(807.45f,-222.75f),simd_make_float2(810.85f,-199.75f),base); /* just in front of the IGN walls */ const float W=f.len,mid=W*.5f;
    // lower storey: six pilasters, three doors, niches
    rect(F,f,0,W,-1,12.6f,.25f,ochre,STONE(12)); slab(F,f,-.3f,W+.3f,12.6f,13.6f,.9f,cream,STONE(16),.1f);
    slab(D,f,-.1f,W+.1f,0,1.1f,.6f,marble,STONE(14),.1f);
    for(float u:{.55f,4.0f,mid-3.2f,mid+3.2f,W-4.0f,W-.55f}){ slab(D,f,u-.42f,u+.42f,1.1f,11.4f,.5f,cream,STONE(18),.2f); slab(D,f,u-.6f,u+.6f,11.4f,12.4f,.75f,cream,STONE(22),.2f); }
    // the frieze with its dedication, in gold on dark stone
    slab(D,f,-.05f,W+.05f,11.45f,12.55f,.86f,black,STONE(6),.1f); letters(D,f,mid,11.68f,.62f,.94f,"IN HONOREM S. REPARATAE V.M.",gold,STONE(55));
    // the great door: two leaves of carved wood in a frame of black marble, a column on either side, a broken pediment and the saint in her medallion
    rect(D,f,mid-2.05f,mid+2.05f,0,6.5f,.3f,black,STONE(8)); rect(D,f,mid-1.45f,mid+1.45f,0,5.7f,.34f,door,STONE(7));
    for(float k:{-.72f,.72f}) for(float y=.35f;y<5.2f;y+=1.28f){ slab(D,f,mid+k-.5f,mid+k+.5f,y,y+1.0f,.08f,panel,STONE(6),.36f); slab(D,f,mid+k-.32f,mid+k+.32f,y+.18f,y+.82f,.06f,door,STONE(8),.43f); }
    rect(D,f,mid-.04f,mid+.04f,0,5.7f,.47f,IRON,MATT);
    for(float k:{-1.f,1.f}){ column(D,f.P(mid+k*2.3f,0,.62f),6.0f,.24f,marble,STONE(30),10); box(D,f.P(mid+k*2.3f,6.15f,.62f),v3(.8f,.32f,.8f),f.yaw(),gold,GILT); }
    slab(D,f,mid-2.75f,mid+2.75f,6.3f,6.8f,.95f,cream,STONE(24),.1f);
    for(float k:{-1.f,1.f}){ tube(D,{f.P(mid+k*2.6f,6.9f,.7f),f.P(mid+k*1.9f,7.55f,.7f),f.P(mid+k*1.25f,7.7f,.7f),f.P(mid+k*.95f,7.35f,.7f)},.2f,.14f,6,cream,STONE(26)); }
    { std::vector<float3> o; const float cy=8.9f; for(int k=0;k<=20;k++){ const float a=TAU*k/20; o.push_back(f.P(mid+cosf(a)*1.15f,cy+sinf(a)*1.35f,.5f)); if(k) tri(D,f.P(mid,cy,.32f),f.P(mid+cosf(TAU*(k-1)/20)*1.15f,cy+sinf(TAU*(k-1)/20)*1.35f,.32f),f.P(mid+cosf(a)*1.15f,cy+sinf(a)*1.35f,.32f),shade(ochre),STONE(8)); }
      tube(D,o,.18f,.18f,6,cream,STONE(28)); figure(D,f.P(mid,7.75f,.55f),2.1f,atan2f(f.n.x,f.n.z),marble,STONE(40)); }
    for(float k:{-1.f,1.f}) tube(D,{f.P(mid+k*1.45f,10.2f,.45f),f.P(mid+k*2.0f,9.4f,.45f),f.P(mid+k*1.6f,8.4f,.45f),f.P(mid+k*2.3f,7.7f,.45f)},.14f,.08f,5,cream,STONE(22));          // garlands
    for(float u:{2.3f,W-2.3f}){ const float w=1.7f,hh=3.9f; arch(D,f,u,0,w,hh,.32f,door,STONE(5)); archRing(D,f,u,hh-w*.5f,w*.5f,.3f,.45f,cream,STONE(24)); rect(D,f,u-.04f,u+.04f,0,hh-w*.5f,.36f,IRON,MATT); pediment(D,f,u-w*.5f-.45f,u+w*.5f+.45f,hh+.55f,.9f,.35f,rose_,cream,20);
        { rect(D,f,u-1.15f,u+1.15f,6.6f,10.4f,.3f,rose_,STONE(14)); arch(D,f,u,6.9f,1.25f,2.9f,.34f,shade(ochre),STONE(8)); figure(D,f.P(u,6.95f,.5f),2.3f,atan2f(f.n.x,f.n.z),marble,STONE(40)); archRing(D,f,u,9.2f,.62f,.2f,.42f,cream,STONE(24)); } }
    for(float u:{mid-4.75f,mid+4.75f}){ rect(D,f,u-1.0f,u+1.0f,2.2f,10.2f,.3f,rose_,STONE(10)); arch(D,f,u,3.2f,1.1f,2.8f,.34f,shade(ochre),STONE(8)); figure(D,f.P(u,3.25f,.5f),2.2f,atan2f(f.n.x,f.n.z),marble,STONE(40)); }
    // upper storey, narrower, with its scrolls and pediment
    const float a=mid-6.4f,b=mid+6.4f; rect(F,f,a,b,13.6f,20.0f,.2f,ochre,STONE(14)); slab(F,f,a-.3f,b+.3f,20.0f,20.7f,.75f,cream,STONE(18),.05f); pediment(F,f,a+.6f,b-.6f,21.05f,3.3f,.25f,ochre,cream,15);
    for(float u:{a+.4f,mid-2.6f,mid+2.6f,b-.4f}) slab(D,f,u-.34f,u+.34f,13.6f,20.0f,.42f,cream,STONE(20),.15f);
    window(D,f,mid,14.5f,2.4f,4.6f,.26f,cream,WARM,28); for(float u:{mid-4.4f,mid+4.4f}){ rect(D,f,u-1.0f,u+1.0f,14.6f,18.6f,.24f,rose_,STONE(14)); arch(D,f,u,15.0f,1.1f,2.8f,.28f,shade(ochre),STONE(8)); figure(D,f.P(u,15.05f,.45f),2.2f,atan2f(f.n.x,f.n.z),marble,STONE(40)); }
    for(float k:{-1.f,1.f}){ const float from=mid+k*6.4f,to=mid+k*(W*.5f-.4f); float3 last=f.P(to,13.6f,.35f); for(int i=1;i<=8;i++){ const float q=i/8.f; const float3 n=f.P(lerpf(to,from,q),13.6f+4.6f*q*q,.35f); tube(F,{last,n},.32f,.32f,5,cream,STONE(18)); last=n; } lathe(D,f.P(to,13.6f,.35f),{simd_make_float2(.35f,0),simd_make_float2(.5f,.7f),simd_make_float2(.15f,1.1f),simd_make_float2(.32f,1.5f),simd_make_float2(.02f,2.1f)},8,[&](int){ return cream; },STONE(24)); }
    cross3(F,f.P(mid,24.7f,.25f),f.t,1.8f);
    // the nave roof behind the front
    { const float3 r0=f.P(mid,0,-.4f),r1=v3(783.f,base,-208.6f),s=f.t; for(float k:{-1.f,1.f}){ quad(F,r0+s*(k*7.f)+up*12.f,r1+s*(k*7.f)+up*12.f,r0+up*18.4f,r1+up*18.4f,tile,TILE); const Face side(simd_make_float2(r0.x+s.x*k*7,r0.z+s.z*k*7),simd_make_float2(r1.x+s.x*k*7,r1.z+s.z*k*7),base); rect(F,side,0,side.len,11.f,12.f,0,ochre,STONE(8)); } tri(F,r0+s*7.f+up*12.f,r0-s*7.f+up*12.f,r0+up*18.4f,ochre,STONE(10)); }
    // the dome of glazed tiles over the crossing
    const float3 dc=v3(777.8f,base+11.f,-208.2f); drum(F,dc,6.2f,9.6f,8,.39f,ochre,14,[&](const Face&g,int){ window(D,g,g.len*.5f,3.6f,1.5f,4.2f,.1f,cream,WARM,34); for(float u:{.35f,g.len-.35f}) slab(D,g,u-.25f,u+.25f,2.6f,8.8f,.3f,cream,STONE(22)); slab(D,g,-.1f,g.len+.1f,8.8f,9.6f,.55f,cream,STONE(28)); });
    lathe(F,dc,{simd_make_float2(6.6f,9.6f),simd_make_float2(6.6f,10.2f),simd_make_float2(5.9f,10.4f)},32,[&](int){ return cream; },STONE(28));
    { const float r=6.0f,hh=7.2f; std::vector<float2> prof; for(int i=0;i<=8;i++){ const float q=1.5707963f*i/8; prof.push_back(simd_make_float2(std::max(1.1f,r*cosf(q)),10.4f+hh*sinf(q))); }
        for(int k=0;k<32;k++) for(size_t i=0;i+1<prof.size();i++){ const float u=TAU*k/32,v=TAU*(k+1)/32; auto at=[&](float q,size_t j){ return dc+v3(cosf(q)*prof[j].x,prof[j].y,sinf(q)*prof[j].x); }; quad(F,at(u,i),at(v,i),at(u,i+1),at(v,i+1),(i==2||i==5)?glazeG:((k+int(i))&1)?glazeY:u8x4{206,140,52,255},TILE); } }
    drum(F,dc+up*17.4f,1.2f,2.6f,8,.39f,cream,40,[&](const Face&g,int){ arch(D,g,g.len*.5f,.4f,g.len*.55f,1.7f,.05f,WARM,GLOW(90)); }); dome(F,dc+up*20.f,1.45f,1.5f,12,glazeG,glazeY,TILE); cross3(F,dc+up*21.8f,f.t,1.7f);
    // the bell tower, with its clock
    const float3 tc=v3(bt->c.x,base,bt->c.y); shell(F,M,*bt,base-1.5f,base+24.f,base,ashlar,STONE(12),tile);
    for(int i=0;i<bt->sides;i++){ const auto&w=M.sides[size_t(bt->side0+i)]; const Face g(w.a,w.b,base); if(g.len<2.5f) continue; for(float y:{12.2f,18.2f,23.5f}) slab(D,g,-.2f,g.len+.2f,y,y+.55f,.5f,cream,STONE(22)); for(float u:{.35f,g.len-.35f}) slab(D,g,u-.3f,u+.3f,0,23.5f,.22f,cream,STONE(12));
        for(float y=.55f;y<12.f;y+=.55f){ rect(D,g,0,g.len,y,y+.03f,.02f,joint,STONE(8)); for(float u=((int(y/.55f))&1)?.5f:1.0f;u<g.len;u+=1.0f) rect(D,g,u,u+.03f,y-.52f,y,.022f,joint,STONE(8)); }
        rect(D,g,.7f,g.len-.7f,13.0f,14.1f,.04f,yellow,STONE(14)); rect(D,g,.7f,g.len-.7f,16.9f,18.0f,.04f,yellow,STONE(14));
        for(float y:{13.55f,17.45f}){ std::vector<float3> o; for(int k=0;k<=18;k++){ const float a=TAU*k/18; o.push_back(g.P(g.len*.5f+cosf(a)*1.25f,y+sinf(a)*.48f,.08f)); } tube(D,o,.07f,.07f,4,cream,STONE(24)); }
        arch(D,g,g.len*.5f,19.2f,1.7f,3.6f,.06f,{38,40,46,255},STONE(4)); for(float y=19.5f;y<22.f;y+=.34f) slab(D,g,g.len*.5f-.82f,g.len*.5f+.82f,y,y+.1f,.22f,{120,112,100,255},STONE(10),.08f); archRing(D,g,g.len*.5f,21.95f,.85f,.24f,.12f,cream,STONE(26));
        const float cu=g.len*.5f; for(int k=0;k<16;k++){ const float x=TAU*k/16,y=TAU*(k+1)/16; tri(D,g.P(cu,15.4f,.1f),g.P(cu+cosf(x)*1.15f,15.4f+sinf(x)*1.15f,.1f),g.P(cu+cosf(y)*1.15f,15.4f+sinf(y)*1.15f,.1f),{255,240,204,255},DIAL(38)); quad(D,g.P(cu+cosf(x)*1.15f,15.4f+sinf(x)*1.15f,.14f),g.P(cu+cosf(y)*1.15f,15.4f+sinf(y)*1.15f,.14f),g.P(cu+cosf(x)*1.4f,15.4f+sinf(x)*1.4f,.14f),g.P(cu+cosf(y)*1.4f,15.4f+sinf(y)*1.4f,.14f),cream,STONE(24)); }
        clockHands(D,g,cu,15.4f,.16f,1.15f);
        if(g.n.x>.8f){ const float h=std::min(1.75f,cu-.5f);                                              // A NOS MORTS: the marble tablet with its names
            slab(D,g,cu-h,cu+h,2.0f,9.4f,.16f,marble,STONE(22),.04f); slab(D,g,cu-h-.2f,cu+h+.2f,9.4f,9.75f,.4f,cream,STONE(26),.04f); slab(D,g,cu-h-.15f,cu+h+.15f,1.65f,2.0f,.34f,cream,STONE(16),.04f);
            letters(D,g,cu,8.72f,.38f,.18f,"A NOS MORTS",{70,58,44,255},MATT); letters(D,g,cu-h*.66f,8.0f,.34f,.18f,"1914",{70,58,44,255},MATT); letters(D,g,cu+h*.66f,8.0f,.34f,.18f,"1918",{70,58,44,255},MATT);
            std::vector<float3> o; for(int k=0;k<=14;k++){ const float a=TAU*k/14; o.push_back(g.P(cu+cosf(a)*.34f,8.12f+sinf(a)*.38f,.22f)); } tube(D,o,.08f,.08f,5,{150,140,104,255},BRONZE);
            for(int col=0;col<4;col++) for(int row=0;row<34;row++){ const float u=cu-h+.2f+col*(2*h-.3f)/4,y=7.4f-row*.155f; rect(D,g,u,u+(.42f+.22f*h01(col*7+row,3))*(2*h/3.5f),y,y+.065f,.17f,{112,102,90,255},MATT); } } }
    drum(F,tc+up*24.f,2.2f,3.2f,8,.39f,cream,30,[&](const Face&g,int){ arch(D,g,g.len*.5f,.4f,g.len*.6f,2.3f,.06f,shade(ochre),STONE(8)); }); dome(F,tc+up*27.2f,2.4f,2.4f,14,glazeG,glazeY,TILE); cross3(F,tc+up*29.9f,f.t,1.6f);
}

// ------------------------------------------------ 4. the Opera: two fronts, on the street and on the sea, and the round roof of the hall
static void operaHouse(const CityGrid& G,CityGeo& O){
    const NiceMap& M=*G.real; const auto*h=houseAt(M,531.8f,-383.9f); if(!h) return; const float base=G.elevation(522.f,-364.f); Pen p(O,h->c,base); Geo&F=p.F,&D=p.D;
    const u8x4 cream={238,226,196,255},white={248,242,226,255},ochre={222,186,132,255},zinc={148,166,164,255},dark={120,140,140,255},marble={240,236,228,255};
    const float top=19.5f; shell(F,M,*h,base-2.f,base+top,base,cream,STONE(7),{150,146,138,255}); ring(F,M,*h,base,top-.5f,1.0f,.7f,white,14);
    for(int side=0;side<2;side++){ const Face f=side?Face(simd_make_float2(508.1f,-420.4f),simd_make_float2(537.1f,-419.8f),base):Face(simd_make_float2(540.2f,-366.9f),simd_make_float2(505.4f,-367.8f),base); const float W=f.len,step=W/5;
        rect(F,f,0,W,-2,6.6f,.1f,ochre,STONE(10)); slab(D,f,-.2f,W+.2f,6.4f,7.2f,.9f,white,STONE(22)); for(float y=1.1f;y<6;y+=1.1f) slab(D,f,0,W,y,y+.08f,.16f,cream,STONE(8),.08f);
        for(int k=0;k<5;k++){ const float u=step*(k+.5f); arch(D,f,u,0,step*.66f,5.3f,.16f,white,STONE(20)); arch(D,f,u,0,step*.52f,4.7f,.22f,AMBER,GLOW(26)); for(float x:{-.18f,.18f}) rect(D,f,u+x*step-.05f,u+x*step+.05f,0,3.4f,.25f,IRON,MATT); archRing(D,f,u,5.3f-step*.33f,step*.33f,.34f,.3f,white,STONE(24));
            window(D,f,u,8.0f,step*.50f,6.6f,.14f,white,WARM,30); pediment(D,f,u-step*.33f,u+step*.33f,14.9f,.9f,.1f,white,white,18);
            slab(D,f,u-step*.32f,u+step*.32f,7.9f,8.1f,.75f,white,STONE(16)); for(float q=-step*.3f;q<=step*.3f;q+=.42f) slab(D,f,u+q-.05f,u+q+.05f,8.1f,8.95f,.1f,white,STONE(16),.62f); slab(D,f,u-step*.32f,u+step*.32f,8.95f,9.1f,.2f,white,STONE(18),.58f);
            rect(D,f,u-1.0f,u+1.0f,16.5f,17.9f,.12f,ochre,STONE(16)); }
        for(int k=0;k<=5;k++){ const float u=std::clamp(step*k,.55f,W-.55f); for(float x:{-.34f,.34f}) column(D,f.P(u+x,7.2f,.5f),8.9f,.24f,white,STONE(26),8); slab(D,f,u-.75f,u+.75f,16.1f,16.7f,.95f,white,STONE(24)); }
        // the attic with its clock and the statues over it
        const float mid=W*.5f; rect(F,f,mid-step*1.5f,mid+step*1.5f,top,top+3.4f,.1f,cream,STONE(14)); slab(F,f,mid-step*1.5f-.2f,mid+step*1.5f+.2f,top+3.4f,top+4.0f,.6f,white,STONE(20)); pediment(F,f,mid-step*.5f,mid+step*.5f,top+4.35f,1.6f,.1f,cream,white,18);
        for(int k=0;k<20;k++){ const float x=TAU*k/20,y=TAU*(k+1)/20; tri(D,f.P(mid,top+1.9f,.18f),f.P(mid+cosf(x)*1.1f,top+1.9f+sinf(x)*1.1f,.18f),f.P(mid+cosf(y)*1.1f,top+1.9f+sinf(y)*1.1f,.18f),{255,236,196,255},DIAL(40)); }
        clockHands(D,f,mid,top+1.9f,.22f,1.1f);
        for(float q:{-1.5f,-.5f,.5f,1.5f}) figure(F,f.P(mid+step*q,top+4.0f,.3f),2.7f,atan2f(f.n.x,f.n.z),marble,STONE(34));
        if(side==0){ Geo&E=O.bNeon[size_t(nearBlock(h->c))]; plaque(E,f.P(mid,7.55f+8.75f,.9f),-f.t,11.f,4,58); } }
    // the two flanks: rows of windows between pilasters
    for(int i=0;i<h->sides;i++){ const auto&w=M.sides[size_t(h->side0+i)]; const Face f(w.a,w.b,base); if(f.len<2.2f||(f.len>30&&fabsf(f.n.z)>.8f)) continue; const int n=std::max(1,int(f.len/4.6f)); const float k_=std::min(1.f,f.len/n*.36f);
        slab(D,f,0,f.len,6.4f,7.0f,.4f,white,STONE(16)); for(int k=0;k<n;k++){ const float u=f.len*(k+.5f)/n; window(D,f,u,1.4f,1.5f*k_,3.8f,.08f,white,AMBER,22); window(D,f,u,8.4f,1.7f*k_,5.4f,.08f,white,WARM,24); window(D,f,u,15.2f,1.2f*k_,2.4f,.08f,white,AMBER,18); }
        for(int k=0;k<=n;k++){ const float u=std::clamp(f.len*k/n,.35f,f.len-.35f); slab(D,f,u-.3f,u+.3f,0,top-.5f,.24f,white,STONE(14)); } }
    // the zinc dome over the hall and the fly tower behind it
    const float3 dc=v3(519.5f,base+top,-389.5f); lathe(F,dc,{simd_make_float2(13.2f,0),simd_make_float2(13.2f,1.6f),simd_make_float2(12.2f,2.0f)},28,[&](int){ return cream; },STONE(10));
    dome(F,dc+v3(0,1.9f,0),12.4f,5.6f,28,zinc,dark,ZINC); lathe(F,dc+v3(0,7.4f,0),{simd_make_float2(1.4f,0),simd_make_float2(1.4f,1.3f),simd_make_float2(1.8f,1.5f),simd_make_float2(.1f,3.0f)},12,[&](int){ return dark; },ZINC);
    box(F,v3(521.f,base+top+3.2f,-408.5f),v3(21,6.4f,19),0,cream,STONE(6)); box(F,v3(521.f,base+top+6.7f,-408.5f),v3(22,.6f,20),0,zinc,ZINC);
}

// ------------------------------------------------ 5. Palais de la Méditerranée: the white Art Deco front on the Promenade
static void palais(const CityGrid& G,CityGeo& O){
    const NiceMap& M=*G.real; const auto*h=houseAt(M,-228.9f,-411.6f),*pod=houseAt(M,-242.1f,-439.7f); if(!h||!pod) return; const float base=G.elevation(-238.f,-446.f); Pen p(O,pod->c,base); Geo&F=p.F,&D=p.D;
    const u8x4 white={244,238,224,255},trim={252,248,238,255},shade_={212,204,188,255},roof={150,148,142,255};
    const Face f(simd_make_float2(-270.1f,-445.9f),simd_make_float2(-207.9f,-439.3f),base); const float W=f.len,pav=14.5f;
    shell(F,M,*h,base-1.5f,base+24.f,base,white,STONE(6),roof); shell(F,M,*pod,base-1.5f,base+19.6f,base,shade_,STONE(5),roof,false);
    // the front: a wall with the two pavilions standing taller than the middle
    rect(F,f,0,W,-1,20.f,.3f,white,STONE(12)); for(float a:{0.f,W-pav}){ rect(F,f,a,a+pav,20.f,27.5f,.3f,white,STONE(13)); slab(F,f,a-.2f,a+pav+.2f,27.5f,28.2f,.9f,trim,STONE(20)); slab(F,f,a+1.2f,a+pav-1.2f,28.2f,29.4f,.5f,trim,STONE(16)); }
    slab(F,f,pav,W-pav,20.f,20.7f,.9f,trim,STONE(20)); slab(F,f,-.2f,W+.2f,8.0f,8.9f,1.1f,trim,STONE(20));
    // ground floor: tall arches, lit from within
    const int n=11; for(int k=0;k<n;k++){ const float u=1.f+(W-2)*(k+.5f)/n,w=(W-2)/n*.70f; arch(D,f,u,0,w+.5f,7.5f,.36f,trim,STONE(22)); arch(D,f,u,0,w,7.1f,.42f,AMBER,GLOW(24)); rect(D,f,u-.04f,u+.04f,0,7.1f-w*.5f,.46f,IRON,MATT); rect(D,f,u-w*.5f,u+w*.5f,3.3f,3.42f,.46f,IRON,MATT); }
    // middle: the great windows between fluted pilasters
    const float m0=pav,m1=W-pav; const int b=7; for(int k=0;k<b;k++){ const float u=m0+(m1-m0)*(k+.5f)/b,w=(m1-m0)/b*.58f; rect(D,f,u-w*.5f,u+w*.5f,9.6f,17.6f,.36f,{255,214,150,255},GLOW(22)); slab(D,f,u-w*.5f-.15f,u+w*.5f+.15f,17.6f,18.0f,.3f,trim,STONE(20),.3f); rect(D,f,u-.05f,u+.05f,9.6f,17.6f,.4f,IRON,MATT); for(float y:{12.2f,14.9f}) rect(D,f,u-w*.5f,u+w*.5f,y,y+.1f,.4f,IRON,MATT); }
    for(int k=0;k<=b;k++){ const float u=m0+(m1-m0)*k/b; slab(D,f,u-.45f,u+.45f,8.9f,18.6f,.5f,trim,STONE(26),.3f); for(float q:{-.22f,0.f,.22f}) slab(D,f,u+q-.035f,u+q+.035f,9.4f,18.f,.08f,shade_,STONE(16),.8f); }
    // the frieze: a procession of figures
    rect(D,f,m0,m1,18.6f,20.f,.34f,shade_,STONE(16)); for(float u=m0+.9f;u<m1-.6f;u+=1.55f) figure(D,f.P(u,18.62f,.5f),1.15f,atan2f(f.n.x,f.n.z),trim,STONE(34));
    // the pavilions: a tall window slot on either side of a great relief — a woman and sea horses
    for(float a:{0.f,W-pav}){ const float c=a+pav*.5f;
        for(float u:{a+2.0f,a+pav-2.0f}){ rect(D,f,u-.75f,u+.75f,10.f,24.6f,.36f,{255,214,150,255},GLOW(18)); for(float y=11.8f;y<24;y+=1.9f) rect(D,f,u-.75f,u+.75f,y,y+.1f,.4f,IRON,MATT); for(float q:{-1.f,1.f}) slab(D,f,u+q*.95f-.18f,u+q*.95f+.18f,9.4f,25.4f,.45f,trim,STONE(24),.3f); }
        rect(D,f,c-3.6f,c+3.6f,10.4f,25.4f,.33f,shade_,STONE(18)); slab(D,f,c-3.9f,c+3.9f,25.4f,26.2f,.5f,trim,STONE(28),.3f); slab(D,f,c-3.9f,c+3.9f,9.6f,10.4f,.5f,trim,STONE(22),.3f);
        figure(F,f.P(c,16.6f,.75f),7.2f,atan2f(f.n.x,f.n.z),trim,STONE(36));
        for(float k:{-1.f,1.f}){ const float3 at=f.P(c+k*2.0f,11.2f,.65f); tube(D,{at,at+f.t*(k*.25f)+v3(0,2.0f,0),at+f.t*(-k*.55f)+v3(0,3.3f,0)},.55f,.34f,7,trim,STONE(32)); tube(D,{at+f.t*(-k*.55f)+v3(0,3.3f,0),at+f.t*(-k*1.25f)+v3(0,2.75f,0)},.34f,.18f,6,trim,STONE(32)); for(float q:{-.4f,.4f}) tube(D,{at+v3(0,1.5f,0),at+f.t*(q-k*.9f)+v3(0,.4f,0)},.14f,.08f,5,trim,STONE(28)); } }
}

// ------------------------------------------------ 6. the station of Nice: Louis XIII pavilions, tall arched windows, slate mansards and the clock
static void station(const CityGrid& G,CityGeo& O){
    const NiceMap& M=*G.real; const auto*h=houseAt(M,-276.2f,640.3f); if(!h) return; const float base=G.elevation(-292.f,626.f); Pen p(O,h->c,base); Geo&F=p.F,&D=p.D;
    const u8x4 wallc={232,208,168,255},stone={244,234,210,255},brick={190,104,76,255},slate={78,88,108,255},lead={128,136,150,255};
    const float eave=9.8f; shell(F,M,*h,base-2.f,base+eave,base,wallc,STONE(8),lead); ring(F,M,*h,base,eave-.35f,.6f,.55f,stone,16); ring(D,M,*h,base,0,1.0f,.25f,stone,8);
    for(int i=0;i<h->sides;i++){ const auto&w=M.sides[size_t(h->side0+i)]; const Face f(w.a,w.b,base); if(f.len<3.f||dot(f.n,v3(.61f,0,-.79f))<-.2f) continue;
        const int n=std::max(1,int(f.len/4.4f)); for(int k=0;k<n;k++){ const float u=f.len*(k+.5f)/n; window(D,f,u,1.0f,2.0f,6.6f,.08f,stone,WARM,24); slab(D,f,u-.2f,u+.2f,7.9f,8.6f,.2f,stone,STONE(20),.05f); }
        for(int k=0;k<=n;k++){ const float u=std::clamp(f.len*k/n,.35f,f.len-.35f); for(float y=0;y<eave-.5f;y+=.9f) slab(D,f,u-(int(y/.9f)&1?.30f:.44f),u+(int(y/.9f)&1?.30f:.44f),y,y+.45f,.14f,brick,STONE(10),.02f); }
        // the mansard over it, and its dormers
        const float3 in=f.n*-2.6f; quad(F,f.P(0,eave+.2f,.1f),f.P(f.len,eave+.2f,.1f),f.P(1.2f,eave+4.4f)+in,f.P(f.len-1.2f,eave+4.4f)+in,slate,TILE);
        for(int k=0;k<n;k+=2){ const float u=f.len*(k+.5f)/n; box(D,f.P(u,eave+1.7f,-.9f),v3(1.5f,2.1f,1.3f),f.yaw(),stone,STONE(18)); arch(D,f,u,eave+.9f,.85f,1.6f,-.22f,WARM,GLOW(20)); pediment(D,f,u-.85f,u+.85f,eave+2.85f,.8f,-.24f,stone,stone,18); } }
    // the middle pavilion with the clock
    const Face m(simd_make_float2(-312.3f,620.f),simd_make_float2(-272.8f,643.8f),base); const float c=m.len*.5f,a=c-8.5f,b=c+8.5f;
    rect(F,m,a,b,-2,15.f,.8f,wallc,STONE(14)); for(float u:{a,b}){ const Face side=u==a?Face(simd_make_float2(m.P(a,0,-3).x,m.P(a,0,-3).z),simd_make_float2(m.P(a,0,.8f).x,m.P(a,0,.8f).z),base):Face(simd_make_float2(m.P(b,0,.8f).x,m.P(b,0,.8f).z),simd_make_float2(m.P(b,0,-3).x,m.P(b,0,-3).z),base); rect(F,side,0,side.len,-2,15.f,0,wallc,STONE(10)); }
    slab(F,m,a-.4f,b+.4f,15.f,15.8f,.9f,stone,STONE(22),.6f); slab(F,m,a-.2f,b+.2f,9.4f,10.0f,.6f,stone,STONE(18),.7f);
    for(float u:{a+.7f,c-3.4f,c+3.4f,b-.7f}) for(float y=0;y<14.6f;y+=.9f) slab(D,m,u-(int(y/.9f)&1?.4f:.6f),u+(int(y/.9f)&1?.4f:.6f),y,y+.45f,.18f,brick,STONE(12),.8f);
    for(float u:{c-5.6f,c,c+5.6f}) window(D,m,u,.6f,3.0f,8.0f,.86f,stone,WARM,30);
    for(float u:{c-5.6f,c+5.6f}) window(D,m,u,10.6f,2.0f,3.6f,.86f,stone,WARM,24);
    rect(D,m,c-2.4f,c+2.4f,10.4f,14.9f,.86f,stone,STONE(22));
    for(int k=0;k<24;k++){ const float x=TAU*k/24,y=TAU*(k+1)/24; auto at=[&](float q,float r,float d){ return m.P(c+cosf(q)*r,12.65f+sinf(q)*r,d); }; tri(F,at(0,0,.92f),at(x,1.7f,.92f),at(y,1.7f,.92f),{255,244,214,255},DIAL(48)); quad(D,at(x,1.7f,1.0f),at(y,1.7f,1.0f),at(x,2.05f,1.0f),at(y,2.05f,1.0f),stone,STONE(26)); }
    clockHands(D,m,c,12.65f,.98f,1.7f);
    pediment(F,m,c-4.f,c+4.f,16.15f,2.4f,.5f,wallc,stone,18); figure(F,m.P(c,18.9f,.5f),2.4f,atan2f(m.n.x,m.n.z),stone,STONE(30));
    { const float3 q[4]={m.P(a,15.8f,.8f),m.P(b,15.8f,.8f),m.P(b,15.8f,-7),m.P(a,15.8f,-7)}; const float3 r0=m.P(a+3.5f,22.f,-3.1f),r1=m.P(b-3.5f,22.f,-3.1f); quad(F,q[0],q[1],r0,r1,slate,TILE); quad(F,q[2],q[3],r1,r0,slate,TILE); tri(F,q[1],q[2],r1,slate,TILE); tri(F,q[3],q[0],r0,slate,TILE); tube(F,{r0,r1},.18f,.18f,6,lead,ZINC); for(float3 x:{r0,r1}) tube(F,{x,x+v3(0,2.4f,0)},.12f,.02f,5,lead,ZINC); }
    // the glass and iron canopy over the doors
    slab(D,m,a-3,b+3,5.6f,5.8f,3.6f,{110,140,150,255},{80,40,0,0},.9f); slab(D,m,a-3,b+3,5.45f,5.62f,.12f,{64,96,88,255},{120,90,0,0},4.4f); for(float u=a-2;u<=b+2;u+=4.2f){ tube(D,{m.P(u,0,4.2f),m.P(u,5.6f,4.2f)},.09f,.07f,6,{64,96,88,255},{120,90,0,0}); box(D,m.P(u,5.25f,3.2f),v3(.3f,.18f,.3f),0,WARM,LAMP(120)); }
}

// ------------------------------------------------ 7. la Tête Carrée: a head whose top half is a cube of aluminium
static void teteCarree(const CityGrid& G,CityGeo& O){
    const NiceMap& M=*G.real; const auto*h=houseAt(M,1056.3f,418.5f); if(!h||h->sides<4) return; const float base=G.elevation(1056.f,419.f); Pen p(O,h->c,base); Geo&F=p.F,&D=p.D;
    const u8x4 alu={184,190,200,255},seam={92,98,110,255},skin={190,192,196,255},lip={168,170,176,255};
    const float3 c=v3(h->c.x,base,h->c.y),up=v3(0,1,0); const float2 e0=M.sides[size_t(h->side0)].b-M.sides[size_t(h->side0)].a; const float3 ax=normalize(v3(e0.x,0,e0.y)),az=v3(-ax.z,0,ax.x);
    // neck and the lower half of the face, looking west over the boulevard
    lathe(F,c,{simd_make_float2(5.4f,-1.5f),simd_make_float2(4.6f,.6f),simd_make_float2(3.4f,3.4f),simd_make_float2(3.5f,5.4f),simd_make_float2(5.0f,6.8f),simd_make_float2(6.2f,9.2f),simd_make_float2(6.6f,11.6f),simd_make_float2(6.7f,14.2f)},22,[&](int){ return skin; },{150,110,4,155});
    const float3 face=dot(az,v3(-1,0,0))>0?az:-az,side=v3(-face.z,0,face.x);
    for(int k=-1;k<=1;k+=2){ tube(F,{c+face*6.6f+side*(k*.1f)+up*10.4f,c+face*6.25f+side*(k*1.5f)+up*10.7f,c+face*5.5f+side*(k*2.9f)+up*10.3f},.46f,.12f,7,lip,{160,100,10,155}); tube(F,{c+face*6.4f+side*(k*.1f)+up*9.55f,c+face*6.05f+side*(k*1.4f)+up*9.45f,c+face*5.45f+side*(k*2.6f)+up*10.1f},.55f,.14f,7,lip,{160,100,10,155}); }
    tube(F,{c+face*5.4f+up*7.2f,c+face*6.0f+up*8.3f},1.3f,.6f,8,skin,{150,110,9,155});
    tube(F,{c+face*6.9f+up*12.4f,c+face*6.75f+up*14.1f},1.15f,.8f,8,skin,{150,110,9,155}); tube(D,{c+face*6.6f+up*11.0f,c+face*7.0f+up*12.2f},.25f,.9f,7,skin,{150,110,9,155});
    // the cube: offices behind slats of aluminium
    const float half=7.05f; const float3 q[4]={c+(ax+az)*half,c+(az-ax)*half,c-(ax+az)*half,c+(ax-az)*half};
    for(int i=0;i<4;i++){ const float3 a=q[i],b=q[(i+1)%4]; Face f(simd_make_float2(a.x,a.z),simd_make_float2(b.x,b.z),base); if(dot(f.n,a+b-c*2.f)<0) f=Face(simd_make_float2(b.x,b.z),simd_make_float2(a.x,a.z),base);
        rect(F,f,0,f.len,14.f,28.4f,0,alu,{215,80,3,155});
        for(int k=1;k<10;k++){ const float y=14.f+k*1.44f; slab(D,f,0,f.len,y-.07f,y+.07f,.22f,seam,{170,90,0,0}); if(k%2) rect(F,f,.8f,f.len-.8f,y+.4f,y+.72f,.04f,COOL,GLOW(k==5?44:20)); }
        for(int k=1;k<6;k++){ const float u=f.len*k/6; slab(D,f,u-.04f,u+.04f,14.f,28.4f,.12f,seam,{170,90,0,0}); }
        for(float y:{14.f,28.25f}) slab(F,f,-.15f,f.len+.15f,y,y+.25f,.3f,{210,216,226,255},{220,60,0,0}); }
    quad(F,q[0]+up*28.4f,q[1]+up*28.4f,q[3]+up*28.4f,q[2]+up*28.4f,alu,{200,110,0,0});
}

// ------------------------------------------------ 8. the war memorial of Rauba-Capeu: a great stele cut into the rock of the castle hill, its urn in the hollow
static void memorial(const CityGrid& G,CityGeo& O){
    const float2 at=simd_make_float2(1221.f,-593.f); const float base=G.elevation(1225.f,-598.f); Pen p(O,at,base); Geo&F=p.F,&D=p.D;
    const u8x4 stone={226,214,190,255},pale={242,234,214,255},deep={176,158,134,255},urn={150,140,122,255},flame={255,150,50,255};
    const float2 t=simd_make_float2(.8f,.6f); const Face f(at-t*13.f,at+t*13.f,base); const float W=f.len,c=W*.5f,H=30.f;
    // the pale paved forecourt, from the foot of the wall towards the sea
    for(int i=-5;i<5;i++) for(int j=0;j<14;j++){ auto at=[&](int a,int b){ const float3 q=f.P(c+a*2.6f,0,b*2.6f); return v3(q.x,G.elevation(q.x,q.z)+.17f,q.z); }; const float3 m=(at(i,j)+at(i+1,j+1))*.5f; if(G.real->tarmac(m.x,m.z)<2.f) continue; quad(D,at(i,j),at(i+1,j),at(i,j+1),at(i+1,j+1),((i+j)&1)?u8x4{170,160,146,255}:u8x4{160,150,138,255},{0,210,0,0}); }
    // the wall, thick, with the hollow in its middle
    box(F,f.P(c,H*.5f-1.f,-4.6f),v3(W,H+2.f,6.f),f.yaw(),deep,STONE(2));
    for(float k:{-1.f,1.f}){ const float u0=k<0?0:c+5.4f,u1=k<0?c-5.4f:W; slab(F,f,u0,u1,-1.f,H-3.4f,1.7f,stone,STONE(6),-1.6f); slab(F,f,k<0?c-6.2f:c+5.4f,k<0?c-5.4f:c+6.2f,0,H-4.2f,2.5f,pale,STONE(9),-1.6f); }
    rect(F,f,c-5.4f,c+5.4f,0,H-3.4f,-1.5f,deep,STONE(5));
    // the arch over the hollow: the corners are filled, then a moulding
    for(float k:{-1.f,1.f}){ float3 corner=f.P(c+k*5.4f,H-3.4f,0); float3 last=f.P(c+k*5.4f,H-9.6f,0); for(int i=1;i<=8;i++){ const float a=1.5707963f*i/8; const float3 q=f.P(c+k*5.4f*cosf(a),H-9.6f+5.4f*sinf(a),0); tri(F,corner,last,q,stone,STONE(6)); last=q; } }
    archRing(F,f,c,H-9.6f,5.1f,.7f,.15f,pale,STONE(11));
    // cornice, attic and the dedication
    slab(F,f,-.6f,W+.6f,H-3.4f,H-2.2f,2.4f,pale,STONE(9),-1.6f); slab(F,f,0,W,H-2.2f,H+.4f,1.6f,stone,STONE(7),-1.6f); slab(F,f,-.4f,W+.4f,H+.4f,H+1.2f,2.2f,pale,STONE(9),-1.6f);
    for(float u=3.2f;u<W-3.f;u+=.62f) if(int(u*7)%9) rect(D,f,u,u+.36f,H-1.5f,H-.45f,.06f,{104,82,56,255},MATT);
    // the two great reliefs
    for(float k:{-1.f,1.f}){ const float u=c+k*9.4f; rect(D,f,u-2.5f,u+2.5f,6.5f,H-6.f,.14f,deep,STONE(6)); for(float y:{6.2f,H-6.f}) slab(D,f,u-2.8f,u+2.8f,y,y+.35f,.45f,pale,STONE(10));
        for(int j=0;j<3;j++) figure(F,f.P(u+(j-1)*1.45f,7.f+(j==1?2.6f:0),.45f),j==1?6.4f:5.0f,atan2f(f.n.x,f.n.z)+(j-1)*.35f*k,pale,STONE(13)); }
    // the urn on its pedestal, and the flame
    box(F,f.P(c,1.6f,-.2f),v3(6.4f,3.2f,2.6f),f.yaw(),pale,STONE(9)); box(F,f.P(c,3.9f,-.2f),v3(4.4f,1.4f,2.0f),f.yaw(),stone,STONE(9));
    lathe(F,f.P(c,4.6f,-.1f),{simd_make_float2(1.1f,0),simd_make_float2(.7f,.7f),simd_make_float2(1.5f,1.8f),simd_make_float2(2.6f,4.2f),simd_make_float2(2.7f,5.6f),simd_make_float2(1.9f,6.8f),simd_make_float2(1.1f,7.3f),simd_make_float2(1.6f,7.9f),simd_make_float2(1.5f,8.4f),simd_make_float2(.4f,9.2f),simd_make_float2(.05f,10.4f)},18,[&](int){ return urn; },STONE(13));
    lathe(D,f.P(c,.0f,2.6f),{simd_make_float2(.7f,0),simd_make_float2(.45f,.8f),simd_make_float2(.9f,1.2f)},10,[&](int){ return urn; },BRONZE); lathe(D,f.P(c,1.15f,2.6f),{simd_make_float2(.5f,0),simd_make_float2(.65f,.4f),simd_make_float2(.2f,1.0f),simd_make_float2(.02f,1.5f)},8,[&](int){ return flame; },LAMP(150));
    // steps and the low walls of the forecourt
    for(int k=0;k<4;k++) slab(F,f,2.f+k*.4f,W-2.f-k*.4f,-1.f,1.1f-k*.34f,1.1f,pale,STONE(3),.1f+k*1.0f);
    for(float u:{-.8f,W+.8f}){ slab(F,f,u-.5f,u+.5f,-1,2.4f,10.f,stone,STONE(4),-.4f); box(D,f.P(u,3.f,9.f),v3(.6f,1.1f,.6f),f.yaw(),WARM,LAMP(90)); }
    O.lamps.push_back({make_float4(f.P(c,2.2f,5.f),24),make_float4(v3(1.f,.62f,.30f)*360,0),make_float4(0,1,0,-1)});
}

// ------------------------------------------------ 9. Place Masséna: arcades round the red houses, the checkered paving, the Fountain of the Sun
static void arcades(const CityGrid& G,CityGeo& O){
    const NiceMap& M=*G.real; const u8x4 stone={240,228,204,255},red={170,74,52,255}; static const float AT[][2]={{274.2f,-175.8f},{260.6f,-146.9f},{338.2f,-111.7f},{355.7f,-136.4f}}; const float2 heart=simd_make_float2(316.f,-160.f);
    for(const auto&at:AT){ const auto*h=houseAt(M,at[0],at[1]); if(!h) continue;
        for(int i=0;i<h->sides;i++){ const auto&w=M.sides[size_t(h->side0+i)]; if(w.hidden) continue; const float2 m=(w.a+w.b)*.5f; if(simd_distance(w.a,w.b)<7.f) continue; const float base=G.elevation(m.x,m.y)+.05f; const Face f(w.a,w.b,base);
            const float3 to=normalize(v3(heart.x-m.x,0,heart.y-m.y)); if(dot(f.n,to)<.35f||G.real->inHouse(m.x+f.n.x*2.f,m.y+f.n.z*2.f)) continue;
            Pen p(O,m,base); Geo&D=p.D; const int n=std::max(1,int(f.len/3.9f)); const float step=f.len/n,r=step*.5f-.34f,spring=3.5f;
            for(int k=0;k<=n;k++){ const float u=std::clamp(step*k,.3f,f.len-.3f); slab(D,f,u-.3f,u+.3f,-.3f,spring,1.0f,stone,STONE(8),.2f); slab(D,f,u-.4f,u+.4f,spring,spring+.3f,1.2f,stone,STONE(10),.2f); }
            for(int k=0;k<n;k++){ const float u=step*(k+.5f); const int K=8; for(int j=0;j<K;j++){ const float a=3.14159265f*j/K,b=3.14159265f*(j+1)/K; quad(D,f.P(u-cosf(a)*r,spring+sinf(a)*r,1.15f),f.P(u-cosf(b)*r,spring+sinf(b)*r,1.15f),f.P(u-cosf(a)*r,spring+r+.55f,1.15f),f.P(u-cosf(b)*r,spring+r+.55f,1.15f),red,STONE(8)); } archRing(D,f,u,spring,r,.22f,1.19f,stone,STONE(13));
                    box(D,f.P(u,spring+r-.5f,.5f),v3(.28f,.42f,.28f),f.yaw(),AMBER,LAMP(120)); }
            slab(D,f,-.1f,f.len+.1f,spring+r+.5f,spring+r+.95f,1.35f,stone,STONE(9)); } }
}
static void paving(const CityGrid& G,CityGeo& O){
    static const float2 PLACE[]={{273,-121},{318,-108},{347,-170},{380,-244},{338,-258},{297,-186}}; const NiceMap& M=*G.real;
    auto inside=[&](float2 q){ bool in=false; for(size_t i=0,j=5;i<6;j=i++){ const float2 a=PLACE[i],b=PLACE[j]; if((a.y>q.y)!=(b.y>q.y)&&q.x<(b.x-a.x)*(q.y-a.y)/(b.y-a.y)+a.x) in=!in; } return in; };
    const float2 ex=simd_make_float2(.906f,.423f),ez=simd_make_float2(-.423f,.906f); const float S=2.4f; int laid=0;          // squares set along the place
    for(int i=-40;i<=40;i++) for(int j=-40;j<=40;j++){ const float2 q=simd_make_float2(326,-180)+ex*(i*S)+ez*(j*S); if(!inside(q)) continue; float2 c[4]={q,q+ex*S,q+ez*S,q+ex*S+ez*S}; bool ok=true; for(float2 k:c) ok&=M.tarmac(k.x,k.y)>.15f&&!M.inHouse(k.x,k.y); if(!ok) continue;
        float3 v[4]; for(int k=0;k<4;k++) v[k]=v3(c[k].x,G.elevation(c[k].x,c[k].y)+.175f,c[k].y); Geo&g=O.bPlain[size_t(nearBlock(q))]; quad(g,v[0],v[2],v[1],v[3],((i+j)&1)?u8x4{196,190,178,255}:u8x4{92,88,86,255},{0,150,0,0}); laid++; }
    printf("nice: %d squares of paving on Place Masséna\n",laid);
}
static void sunFountain(const CityGrid& G,CityGeo& O){
    const float2 q=simd_make_float2(371.5f,-278.f); const float base=G.elevation(q.x,q.y)+.12f; Pen p(O,q,base); Geo&F=p.F,&D=p.D; const float3 c=v3(q.x,base,q.y),up=v3(0,1,0);
    const u8x4 stone={222,206,182,255},marble={244,240,230,255},bronze={84,132,112,255},water={40,120,140,255};
    lathe(F,c,{simd_make_float2(8.4f,-.5f),simd_make_float2(8.4f,.55f),simd_make_float2(8.15f,.85f),simd_make_float2(7.6f,.85f),simd_make_float2(7.5f,.3f)},40,[&](int){ return stone; },STONE(13));
    lathe(F,c,{simd_make_float2(7.55f,.55f),simd_make_float2(4.f,.56f),simd_make_float2(0,.57f)},40,[&](int){ return water; },WATER);
    for(int k=0;k<40;k++){ const float a=TAU*k/40; box(D,c+v3(cosf(a)*7.2f,.6f,sinf(a)*7.2f),v3(.22f,.08f,.22f),0,{80,220,255,255},LAMP(130)); }
    lathe(F,c,{simd_make_float2(2.2f,.4f),simd_make_float2(1.9f,1.3f),simd_make_float2(1.1f,1.6f),simd_make_float2(.95f,3.4f),simd_make_float2(1.5f,3.7f),simd_make_float2(1.4f,4.0f),simd_make_float2(0,4.0f)},18,[&](int){ return stone; },STONE(26));
    figure(F,c+up*4.0f,5.6f,-.4f,marble,STONE(38));          // Apollo, with the horses of the sun over his head
    for(float k:{-1.f,0.f,1.f}){ const float3 a=c+up*9.2f+v3(k*.35f,0,0); tube(D,{a,a+v3(k*.45f,.55f,.35f),a+v3(k*.65f,.5f,.75f)},.2f,.08f,6,bronze,BRONZE); }
    for(int k=0;k<5;k++){ const float a=TAU*k/5+.3f; const float3 o=c+v3(cosf(a)*4.9f,.5f,sinf(a)*4.9f); box(F,o+up*.35f,v3(1.5f,.9f,1.5f),-a,stone,STONE(18)); figure(F,o+up*.75f,2.4f,atan2f(cosf(a),sinf(a)),bronze,BRONZE);
        for(int j=0;j<3;j++){ const float w=a+(j-1)*.09f; float3 last=o+up*1.4f; const float3 d=v3(-cosf(w),0,-sinf(w)); for(int i=1;i<=5;i++){ const float s=i/5.f; const float3 n=o+d*(3.0f*s)+up*(1.4f+1.7f*s-2.6f*s*s); tube(D,{last,n},.035f,.03f,4,{210,240,255,255},LAMP(46)); last=n; } } }
    for(float a:{.9f,3.0f,5.1f}) O.lamps.push_back({make_float4(c+v3(cosf(a)*5.5f,1.2f,sinf(a)*5.5f),13),make_float4(v3(.25f,.72f,1.f)*110,0),make_float4(0,1,0,-1)});
}
}
// ------------------------------------------------ the relief of the Negresco, over one side of the walls negrescoFront draws (same bays, same floors)
static void negrescoDress(Geo&P,float3 a,float3 b,float base,float top,const Spec&s,int bays){
    using namespace mon; const float w=simd_distance(simd_make_float2(a.x,a.z),simd_make_float2(b.x,b.z)); if(w<1.9f||bays<1) return;
    const Face f(simd_make_float2(a.x,a.z),simd_make_float2(b.x,b.z),base); const size_t from=P.v.size(); const float H=top-base,bay=w/bays,r=std::min(1.15f,bay*.33f),spring=std::min(2.9f,s.gh-r-.65f);
    const u8x4 white={250,246,234,255},cream={238,228,206,255},iron={36,40,44,255},gold={232,178,66,255};
    for(int i=0;i<=bays;i++){ const float u0=std::max(0.f,i*bay-(bay*.5f-r-.12f)),u1=std::min(w,i*bay+(bay*.5f-r-.12f)); if(u1-u0<.15f) continue;          // rusticated piers
        for(float y=.05f;y<spring+.2f;y+=.62f) slab(P,f,u0,u1,y,y+.52f,.28f,cream,STONE(12),.1f); }
    slab(P,f,-.15f,w+.15f,s.gh+.04f,s.gh+.2f,.74f,white,STONE(30),0);
    const float first=s.gh+(1+s.sill)*s.fh;                                                   // one long balcony on the noble floor
    slab(P,f,0,w,first-.2f,first-.03f,.86f,white,STONE(30),0); slab(P,f,0,w,first+.88f,first+.96f,.08f,iron,MATT,.76f);
    for(float u=.15f;u<w;u+=.28f) rect(P,f,u-.02f,u+.02f,first,first+.9f,.8f,iron,MATT);
    for(int i=0;i<=bays;i++){ const float u=std::clamp(i*bay,.24f,w-.24f);                    // engaged columns over three floors, and the consoles
        slab(P,f,u-.14f,u+.14f,first-.68f,first-.2f,.62f,white,STONE(22),0);
        const float y0=first+.05f,y1=std::min(H-1.3f,s.gh+4*s.fh-.35f); if(y1-y0>2){ column(P,f.P(u,y0,.34f),y1-y0,.16f,white,STONE(26),7); slab(P,f,u-.3f,u+.3f,y1,y1+.22f,.62f,white,STONE(30),0); } }
    for(int fl=0;fl<s.nf;fl++) for(int i=0;i<bays;i++){ const float sill=s.gh+(fl+s.sill)*s.fh,h=s.fh*s.wh; if(sill+h>H-.2f) break; const float u=(i+.5f)*bay,half=bay*s.ww*.5f;
        for(float k:{-1.f,1.f}) slab(P,f,u+k*(half+.07f)-.07f,u+k*(half+.07f)+.07f,sill,sill+h+.1f,.24f,white,STONE(18),0);
        if(fl!=1) for(float k:{-1.f,1.f}) slab(P,f,u+k*half-.08f,u+k*half+.08f,sill-.5f,sill-.15f,.5f,cream,STONE(14),0);
        if(fl==1||fl==3){ const float y=sill+h+.3f; const float3 l=f.P(u-half-.22f,y,.27f),m=f.P(u,y+.52f,.27f),rr=f.P(u+half+.22f,y,.27f); tube(P,{l,m,rr},.09f,.09f,4,white,STONE(34)); tube(P,{l,rr},.08f,.08f,4,white,STONE(28)); } }
    slab(P,f,-.2f,w+.2f,H-.62f,H-.3f,.92f,white,STONE(38),0); slab(P,f,-.1f,w+.1f,H-1.05f,H-.92f,.44f,cream,STONE(20),0);                 // the great cornice and its modillions
    for(float u=.25f;u<w;u+=.62f) slab(P,f,u-.09f,u+.09f,H-.9f,H-.62f,.72f,white,STONE(18),0);
    if(w>20){ const int mid=bays/2; const float u0=(mid-1)*bay,u1=(mid+2)*bay;                // the middle of a long front steps forward, under its own pediment
        for(float u:{u0,u0+.5f,u1-.5f,u1}) slab(P,f,u-.17f,u+.17f,s.gh+.2f,H-.62f,.6f,white,STONE(30),0);
        pediment(P,f,u0-.3f,u1+.3f,H+.25f,2.3f,.5f,cream,white,30); const float3 c=f.P((u0+u1)*.5f,H+1.05f,.6f); std::vector<float3> o; for(int k=0;k<=12;k++){ const float q=TAU*k/12; o.push_back(c+f.t*(cosf(q)*.55f)+v3(0,sinf(q)*.55f,0)); } tube(P,o,.12f,.12f,5,gold,GILT); }
    if(f.n.z<-.6f){ const int i0=w>20?bays-3:0;                                                // gold awnings over the arches that look at the sea
        for(int i=std::max(0,i0);i<bays;i++){ const float u=(i+.5f)*bay; for(int k=0;k<6;k++){ const float q0=k*.5235988f,q1=q0+.5235988f; auto at=[&](float q,float out_,float y){ return f.P(u+cosf(q)*(r+.1f),y+sinf(q)*(out_>.5f?.25f:r*.7f),out_); };
                quad(P,at(q0,.2f,spring),at(q1,.2f,spring),at(q0,1.15f,spring-.25f),at(q1,1.15f,spring-.25f),k&1?gold:u8x4{214,160,54,255},MATT); } } }
    finish(P,from,base);
}
// two floors of arched windows round the tower, between columns, with a balcony all round
static void negrescoTower(const CityGrid& G,CityGeo& O){
    using namespace mon; const auto*h=houseAt(*G.real,-640.2f,-480.6f); if(!h) return; const float eaves=h->lo+19.2f,R=7.72f; const float2 c=simd_make_float2(-616.2f,-495.2f);
    Geo&P=O.bPlain[size_t(farBlock(h->c))]; const size_t from=P.v.size(); const u8x4 white={250,246,234,255},iron={36,40,44,255};
    for(int k=0;k<14;k++){ const float a=TAU*k/14,b=TAU*(k+1)/14; const Face f(c+simd_make_float2(cosf(a),sinf(a))*R,c+simd_make_float2(cosf(b),sinf(b))*R,eaves); const float m=f.len*.5f,bulge=R*(1-cosf(TAU/28));
        for(float y:{.55f,4.55f}) window(P,f,m,y,1.5f,2.7f,bulge+.04f,white,AMBER,26);
        column(P,f.P(0,.2f,.18f),7.1f,.2f,white,STONE(36),6);
        slab(P,f,-.05f,f.len+.05f,3.7f,3.95f,bulge+.8f,white,STONE(34),0); slab(P,f,0,f.len,4.75f,4.83f,.08f,iron,MATT,bulge+.68f); for(float u=.2f;u<f.len;u+=.4f) rect(P,f,u-.025f,u+.025f,3.95f,4.8f,bulge+.72f,iron,MATT); }
    finish(P,from,eaves-19.2f);
}
// the front door, at the foot of the dome: a tall lit arch, a glass canopy fanning out over it, flags, red carpet and two doormen
static void negrescoEntrance(const CityGrid& G,CityGeo& O){
    using namespace mon; const float2 door=simd_make_float2(-614.1f,-501.4f),out2=simd_normalize(simd_make_float2(.40f,-.92f)),along=simd_make_float2(-out2.y,out2.x);
    const float base=G.elevation(door.x+out2.x*3,door.y+out2.y*3)+.15f; const Face f(door-along*2.f,door+along*2.f,base); Geo&P=O.bPlain[size_t(nearBlock(door))]; const size_t from=P.v.size();
    const u8x4 white={250,246,234,255},gold={240,188,72,255},glass={150,196,206,255},red={176,30,40,255},coat={150,28,36,255};
    arch(P,f,2,0,2.9f,4.3f,.62f,WARM,GLOW(40)); archRing(P,f,2,2.85f,1.45f,.3f,.7f,gold,GILT); for(float u:{1.3f,2.f,2.7f}) rect(P,f,u-.04f,u+.04f,0,2.85f,.66f,gold,GILT); rect(P,f,.55f,3.45f,2.8f,2.92f,.66f,gold,GILT);
    for(float u:{.35f,3.65f}){ column(P,f.P(u,0,.75f),4.3f,.2f,white,STONE(34),8); box(P,f.P(u,2.2f,1.1f),v3(.24f,.42f,.24f),f.yaw(),WARM,LAMP(40)); }
    const float3 hub=f.P(2,4.75f,.55f); float3 lastIn{},lastOut{}; for(int k=0;k<=10;k++){ const float q=3.14159265f*k/10; const float3 in_=hub+f.t*(cosf(q)*1.7f)+f.n*(sinf(q)*.5f),o=hub+f.t*(cosf(q)*3.4f)+f.n*(sinf(q)*3.2f)+v3(0,.75f,0);
        if(k){ quad(P,lastIn,in_,lastOut,o,k&1?glass:dim(glass,.88f),{60,12,0,0}); quad(P,lastOut,o,lastOut-v3(0,.28f,0),o-v3(0,.28f,0),gold,GILT); }
        tube(P,{in_,o},.045f,.045f,4,gold,GILT); box(P,o-v3(0,.36f,0),v3(.12f,.12f,.12f),f.yaw(),WARM,LAMP(40)); lastIn=in_; lastOut=o; }
   
    quad(P,f.P(.8f,.05f,.6f),f.P(3.2f,.05f,.6f),f.P(.8f,.05f,4.6f),f.P(3.2f,.05f,4.6f),red,MATT);
    for(float u:{.9f,3.1f}) figure(P,f.P(u<2?.25f:3.75f,.05f,1.7f),1.85f,atan2f(f.n.x,f.n.z),coat,MATT);
    { static const u8x4 FLAG[5][3]={{{30,62,150,255},{240,240,240,255},{206,34,44,255}},{{40,60,140,255},{240,200,60,255},{40,60,140,255}},{{206,34,44,255},{240,240,240,255},{206,34,44,255}},{{30,130,70,255},{240,240,240,255},{206,34,44,255}},{{28,30,34,255},{214,40,40,255},{240,190,50,255}}};
      for(int k=0;k<5;k++){ const float u=-1.6f+k*1.8f; const float3 foot=f.P(u,6.5f,.4f),tip=foot+f.n*1.9f+v3(0,1.25f,0); tube(P,{foot,tip},.045f,.03f,4,white,DM);
          for(int j=0;j<3;j++){ const float3 p0=foot+(tip-foot)*(.35f+j*.22f),p1=foot+(tip-foot)*(.35f+(j+1)*.22f),drop=v3(0,-1.05f,0); both(P,p0,p1,p0+drop,p1+drop,FLAG[k][j],{0,200,0,0}); } } }
    finish(P,from,base);
    O.lamps.push_back({make_float4(f.P(2,3.6f,3.f),14),make_float4(v3(1.f,.76f,.42f)*210,0),make_float4(0,-1,0,-1)});
}
static void monuments(const CityGrid& G,CityGeo& O){
    size_t before=0; for(const auto&g:O.bPlain) before+=g.i.size();
    mon::russian(G,O); mon::notreDame(G,O); mon::reparate(G,O); mon::operaHouse(G,O); mon::palais(G,O); mon::station(G,O); mon::teteCarree(G,O); mon::memorial(G,O); mon::arcades(G,O); mon::paving(G,O); mon::sunFountain(G,O); negrescoEntrance(G,O); negrescoTower(G,O);
    size_t after=0; for(const auto&g:O.bPlain) after+=g.i.size(); printf("nice: landmarks, %zu k triangles\n",(after-before)/3000);
}
