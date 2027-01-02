// The lanes of the old town, after photographs of it: worn foot of the walls, downpipes and cables, washing at the windows and
// across the lane, wrought-iron lanterns, bougainvillea and pots by the doors, menu slates, café terraces where the lane is
// wide enough, and people. Everything stays against the walls or above a rider's head: the lanes are still for riding.
// Houses and lanes come from IGN; all of this is ours. Included by nicecity.h, inside namespace nicetown.
#pragma once

namespace oldtown {
// lit (nicecity.h) = where a lantern already casts light: one every dozen metres is enough for the eye and the machine. count = walls, climbers, pots, tables
static int firstKind=0, tables=0;
static constexpr u8x4 cloth_={0,200,0,0}, zinc={136,140,140,255}, rust={142,96,70,255}, black={24,24,26,255};

// does this wall look onto a lane closed to cars, and how far is the house opposite
static bool lane(const CityGrid& G,float2 a,float2 b,float& width){
    const NiceMap&M=*G.real; const float2 t=simd_normalize(b-a),n=simd_make_float2(t.y,-t.x),m=(a+b)*.5f,q=m+n*.8f;
    if(M.walkway(q.x,q.y)>3.5f||M.tarmac(q.x,q.y)<0.f||M.inHouse(q.x,q.y)) return false;
    width=1.2f; while(width<9.f&&!M.inHouse(m.x+n.x*(width+.3f),m.y+n.y*(width+.3f))) width+=.3f;
    return width>1.9f;
}
// ---------------------------------------------------------------- plants, grown once and set down many times; the wall is behind them, at z=0
static void petal(Geo&g,float3 p,float3 face,float size,u8x4 col){
    const float3 e=normalize(cross(fabsf(face.y)<.9f?v3(0,1,0):v3(1,0,0),face))*size,f=cross(face,e);
    quad(g,p-e,p-f,p+f,p+e,col,{0,190,0,0}); quad(g,p-f,p-e,p+e,p+f,col,{0,190,0,0});
}
static void blooms(Geo&g,float3 c,float r,float ry,int n,float size,int seed){
    static const u8x4 PINK[3]={{226,42,128,255},{240,80,156,255},{196,28,112,255}};
    for(int i=0;i<n;i++){ const float y=1-2*(i+.5f)/n,a=i*2.39996f+seed*1.7f,k=sqrtf(std::max(0.f,1-y*y)); float3 d=v3(cosf(a)*k,y,fabsf(sinf(a))*k+.25f); d=normalize(d);
        petal(g,c+v3(d.x*r,d.y*ry,d.z*r)*(.86f+.28f*h01(seed+i,3)),d,size*(.7f+.6f*h01(seed,i)),PINK[(seed+i/3)%3]); }
}
static void climber(Grown&T,int v){
    static const float CLUMP[10][3]={{-.25f,2.9f,.34f},{.35f,3.5f,.46f},{-.55f,4.0f,.52f},{.1f,4.5f,.62f},{.85f,4.4f,.48f},{-.95f,4.9f,.44f},{-.25f,5.2f,.56f},{.6f,5.5f,.50f},{1.35f,4.9f,.36f},{.1f,6.0f,.36f}};
    static const int CARDS[3]={40,16,6},PETALS[3]={64,16,5}; static const float LEAF[3]={.34f,.52f,.85f},FLOWER[3]={.046f,.095f,.19f};
    const u8x4 bark={112,92,70,255},green={84,112,56,255}; const float flip=v==1?-1.f:1.f;
    for(int l=0;l<3;l++){
        tube(T.lod[l],{v3(0,-.2f,.10f),v3(.09f*flip,1.1f,.06f),v3(-.10f*flip,2.2f,.07f),v3(.02f,3.4f,.09f),v3(.18f*flip,4.6f,.08f)},.055f,.025f,l?3:6,bark,{0,230,0,0});
        if(l<2) for(int i=0;i<10;i+=2) tube(T.lod[l],{v3(0,2.4f+.18f*i,.08f),v3(CLUMP[i][0]*flip,CLUMP[i][1],.12f)},.022f,.01f,3,bark,{0,230,0,0});
        for(int i=0;i<10;i++){ if(v==2&&(i==8||i==5)) continue; const float r=CLUMP[i][2]; const float3 c=v3(CLUMP[i][0]*flip*(v==2?.75f:1.f),CLUMP[i][1]+(v==2?.5f:0.f),.14f+r*.25f);
            sprays(T.leaf[l],c,r*.9f,r*.75f,CARDS[l],LEAF[l],green,v*97+i*31,c-v3(0,0,.4f)); blooms(T.lod[l],c,r,r*.8f,int(PETALS[l]*(i<3?.5f:1.f)),FLOWER[l],v*13+i*7); }
        for(int i=0;i<6&&l<2;i++){ const float y=.7f+.36f*i; const float3 c=v3(((i&1)?.16f:-.14f)*flip,y,.12f); sprays(T.leaf[l],c,.16f,.2f,l?5:12,LEAF[l]*.6f,green,i*11+v,c-v3(0,0,.3f)); if(i>2) blooms(T.lod[l],c,.14f,.16f,l?3:11,FLOWER[l]*.9f,i+v); }
    }
}
// a terracotta pot with a shrub, or with flowers
static void potted(Grown&T,bool flowers){
    const u8x4 clay={178,96,62,255},lip={196,112,74,255},soil={70,52,40,255},green={74,114,52,255};
    for(int l=0;l<3;l++){
        const int seg=l==0?9:l==1?6:4;
        lathe(T.lod[l],v3(0,0,0),{simd_make_float2(.13f,0),simd_make_float2(.19f,.34f),simd_make_float2(.215f,.35f),simd_make_float2(.215f,.40f),simd_make_float2(.17f,.40f),simd_make_float2(.01f,.37f)},seg,[&](int i){ return i==4?soil:i?lip:clay; },{0,205,0,0});
        const float3 c=v3(0,flowers?.56f:.72f,0); sprays(T.leaf[l],c,.25f,flowers?.2f:.36f,l==0?36:l==1?14:5,l==0?.22f:l==1?.34f:.55f,green,flowers?7:3,c-v3(0,.2f,0));
        if(flowers) for(int i=0,n=l==0?30:l==1?10:4;i<n;i++){ const float a=i*2.39996f,r=.22f*sqrtf((i+.5f)/n); const float3 p=c+v3(cosf(a)*r,.16f-.45f*r+.05f*h01(i,2),sinf(a)*r); petal(T.lod[l],p,normalize(p-c+v3(0,.2f,0)),l==0?.045f:l==1?.08f:.13f,i%3==0?u8x4{244,236,226,255}:u8x4{214,36,44,255}); }
    }
}
static void begin(CityGeo&O){
    lit.clear(); tables=0; for(int&k:count) k=0; firstKind=int(O.grown.size()); O.grown.resize(size_t(firstKind)+5);
    for(int v=0;v<3;v++){ Grown&T=O.grown[size_t(firstKind+v)]; climber(T,v); const float U[3]={34,90,300}; for(int l=0;l<3;l++) T.upto[l]=U[l]; }
    for(int v=0;v<2;v++){ Grown&T=O.grown[size_t(firstKind+3+v)]; potted(T,v==1); const float U[3]={20,48,150}; for(int l=0;l<3;l++) T.upto[l]=U[l]; }
}
static void plant(CityGeo&O,int kind,float3 p,float2 n,float scale,float r){ O.grown[size_t(firstKind+kind)].at.push_back({simd_make_float4(p.x,p.y,p.z,scale),simd_make_float4(atan2f(n.x,n.y),0,0,r)}); }

// ---------------------------------------------------------------- one wall
struct Wall {
    const CityGrid&G; float2 a,b,t,n; float len,base,top,width; int bays; const Spec&s;
    float street(float u) const { const float2 q=a+t*u+n*.25f; return G.elevation(q.x,q.y)+.15f; }                      // the paving under the wall, u metres along it
    float3 at(float u,float y,float out) const { const float2 q=a+t*u+n*out; return v3(q.x,y,q.y); }
    float yaw() const { return yawOf(v3(t.x,0,t.y)); }
};
static void both(Geo&g,float3 a,float3 b,float3 c,float3 d,u8x4 col,u8x4 mr){ quad(g,a,b,c,d,col,mr); quad(g,b,a,d,c,col,mr); }
// the door or the garage of a bay, as the wall shader draws them (niceGround): 0 none, else half its width
static float doorway(const Wall&w,int bay){ const float wide=w.len/w.bays,h=h01(bay+int(uint8_t(w.s.seed))*19,321); return h<.20f?std::min(.72f,wide*.34f):h>.90f&&wide>2.4f?std::min(1.25f,wide*.44f):0.f; }

// the foot of the wall: rough stone or an old, stained render, with a ragged top edge
static void plinth(const Wall&w,Geo&P,int seed){
    const bool stones=h01(seed,51)<.35f; const float3 worn=w.s.tint*.34f+v3(.07f,.052f,.04f);
    const u8x4 col=stones?u8x4{128,112,94,255}:pack(worn,255); const u8x4 mr={0,225,0,uint8_t(stones?156:0)}; const float wide=w.len/w.bays,high=.62f+.34f*h01(seed,52);
    auto piece=[&](float u0,float u1,int k){ if(u1-u0<.1f) return; const int m=std::max(1,int((u1-u0)/.8f)); for(int j=0;j<m;j++){ const float p=lerpf(u0,u1,float(j)/m),q=lerpf(u0,u1,float(j+1)/m),y0=w.street(p),y1=w.street(q),h0=high+(stones?.02f:.18f*(h01(seed+k*7+j,53)-.5f)),h1=high+(stones?.02f:.18f*(h01(seed+k*7+j+1,53)-.5f));
        quad(P,w.at(p,y0-.25f,.028f),w.at(q,y1-.25f,.028f),w.at(p,y0+h0,.028f),w.at(q,y1+h1,.028f),col,mr); } };
    for(int k=0;k<w.bays;k++){ const float mid=(k+.5f)*wide,half=doorway(w,k); if(half>0){ piece(k*wide,mid-half-.14f,k); piece(mid+half+.14f,(k+1)*wide,k+40); } else piece(k*wide,(k+1)*wide,k); }
}
static void pipes(const Wall&w,Geo&P,int seed){
    const u8x4 col=h01(seed,61)<.5f?zinc:rust; const float u=h01(seed,62)<.5f?.16f:w.len-.16f,y=w.street(u),high=w.top-.25f;
    tube(P,{w.at(u,high,.22f),w.at(u,high-.35f,.09f),w.at(u,y+.35f,.09f),w.at(u,y+.08f,.2f)},.055f,.055f,6,col,{110,120,0,0});
    for(float h=y+1.2f;h<high-.5f;h+=2.9f) box(P,w.at(u,h,.06f),v3(.16f,.045f,.12f),w.yaw(),black,DM);
}
// black cables clipped along the front, with their droops and a box
static void cables(const Wall&w,Geo&P,int seed){
    const float h=w.base+3.35f+1.1f*h01(seed,71);
    for(int c=0;c<2;c++){ std::vector<float3> line; for(float u=.1f;;u+=1.9f){ const float v=std::min(u,w.len-.1f); line.push_back(w.at(v,h+c*.16f-((line.size()&1)?.07f+.05f*c:0.f),.05f+.02f*c)); if(v>=w.len-.1f) break; } if(line.size()>1) tube(P,line,.011f,.011f,3,black,DM); }
    const float u=w.len*(.2f+.6f*h01(seed,72)); box(P,w.at(u,h+.02f,.07f),v3(.22f,.28f,.1f),w.yaw(),zinc,{60,140,0,0}); tube(P,{w.at(u,h,.06f),w.at(u+.12f,h-1.1f,.05f)},.01f,.01f,3,black,DM);
}
static u8x4 linen(int k){ static const u8x4 C[9]={{242,240,234,255},{232,226,212,255},{84,122,178,255},{182,48,44,255},{222,164,56,255},{52,62,82,255},{226,150,160,255},{96,148,122,255},{246,246,246,255}}; return C[(k%9+9)%9]; }
// pieces of washing hung from a line between two points
static void washing(Geo&P,float3 p,float3 q,float sag,int seed){
    const float3 d=q-p; const float len=length(d); if(len<.6f) return; const float3 t=d/len,up=v3(0,1,0);
    auto at=[&](float u){ const float k=u/len; return p+t*u-up*(sag*4*k*(1-k)); };
    std::vector<float3> rope; for(int i=0;i<=6;i++) rope.push_back(at(len*i/6)); tube(P,rope,.008f,.008f,3,{190,184,170,255},cloth_);
    int k=0; for(float u=.18f;u<len-.3f;k++){ const float wide=.24f+.34f*h01(seed+k,81),high=.34f+.5f*h01(seed+k,82); if(u+wide>len-.12f) break; if(h01(seed+k,83)<.8f){ const u8x4 c=linen(int(h01(seed+k,84)*9)); const float3 a=at(u),b=at(u+wide),side=cross(t,up)*(.06f*(h01(seed+k,85)-.5f));
        both(P,a-up*high+side,b-up*high+side,a,b,c,cloth_); } u+=wide+.08f+.16f*h01(seed+k,86); }
}
// a rail under some windows, with the day's washing; and now and then a line from one side of the lane to the other
static void laundry(const Wall&w,Geo&P,int seed){
    const float wide=w.len/w.bays,win=wide*w.s.ww;
    for(int f=0;f<w.s.nf;f++) for(int i=0;i<w.bays;i++){ if(h01(seed+f*13+i*5,91)>.13f) continue; const float y=w.base+w.s.gh+(f+w.s.sill)*w.s.fh-.08f; if(y+1.f>w.top) continue; const float u=(i+.5f)*wide,half=std::min(wide*.5f-.04f,win*.5f+.22f);
        for(float k:{-half,half}) tube(P,{w.at(u+k,y+.06f,0),w.at(u+k,y,.34f)},.014f,.014f,3,black,DM); washing(P,w.at(u-half,y,.33f),w.at(u+half,y,.33f),.04f,seed+f*7+i); }
    if(w.width>2.4f&&w.width<7.5f&&w.s.nf>1&&h01(seed,92)<.2f){ const float u=w.len*(.2f+.6f*h01(seed,93)),y=std::min(w.top-.5f,w.base+w.s.gh+w.s.fh*(1.f+h01(seed,94)))-.1f; if(y>w.base+4.2f) washing(P,w.at(u,y,.02f),w.at(u,y+.1f,w.width-.04f),.22f,seed+500); }
    else if(w.width>2.4f&&w.width<9.f&&h01(seed,95)<.3f){ const float u=w.len*h01(seed,96),y=w.base+std::min(w.top-w.base-.4f,5.2f+3.f*h01(seed,97)); tube(P,{w.at(u,y,0),w.at(u+.5f,y-.24f,w.width*.5f),w.at(u+.9f,y+.08f,w.width)},.012f,.012f,3,black,DM); }
}
// a wrought-iron lantern on its scroll
static void lantern(CityGeo&O,const Wall&w,Geo&P,float u){
    const float y=w.street(u)+3.35f; if(y+.6f>w.top) return; const float3 head=w.at(u,y,.46f),up=v3(0,1,0);
    box(P,w.at(u,y+.22f,.025f),v3(.09f,.62f,.05f),w.yaw(),black,DM);
    tube(P,{w.at(u,y+.44f,.04f),w.at(u,y+.56f,.24f),w.at(u,y+.52f,.42f),w.at(u,y+.38f,.46f),w.at(u,y+.25f,.46f)},.018f,.016f,4,black,DM);
    tube(P,{w.at(u,y-.06f,.04f),w.at(u,y+.14f,.12f),w.at(u,y+.28f,.26f),w.at(u,y+.46f,.25f),w.at(u,y+.44f,.17f),w.at(u,y+.34f,.18f)},.012f,.012f,4,black,DM);
    box(P,head,v3(.19f,.30f,.19f),w.yaw(),pack(v3(1.f,.62f,.26f),255),{0,46,85,255});
    for(float s:{-.105f,.105f}) for(float d:{-.105f,.105f}) tube(P,{w.at(u+s,y-.16f,.46f+d),w.at(u+s,y+.16f,.46f+d)},.013f,.013f,3,black,DM);
    box(P,head+up*.185f,v3(.30f,.055f,.30f),w.yaw(),black,DM); box(P,head+up*.235f,v3(.17f,.06f,.17f),w.yaw(),black,DM); box(P,head-up*.185f,v3(.15f,.055f,.15f),w.yaw(),black,DM);
    const float2 q=w.a+w.t*u; for(const auto&l:lit) if(simd_distance(l,q)<12.f) return; lit.push_back(q);
    O.lamps.push_back({make_float4(w.at(u,y-.1f,.85f),11),make_float4(v3(1.f,.62f,.28f)*46,0),make_float4(0,-1,0,-1)});
}
// a menu slate: framed, with a few lines of chalk, on the wall or standing on the paving
static void slate(Geo&P,float3 c,float3 t,float3 n,float wide,float high,float lean,int seed){
    const float3 up=v3(0,1,0),r=t*(wide*.5f),u=up*(high*.5f)-n*(lean*high*.5f); const u8x4 wood={150,104,62,255},board_={34,40,38,255},chalk={232,232,222,255};
    quad(P,c-r-u,c+r-u,c-r+u,c+r+u,wood,{0,190,0,0}); const float3 o=n*.008f,ri=r*.86f,ui=u*.88f; quad(P,c-ri-ui+o,c+ri-ui+o,c-ri+ui+o,c+ri+ui+o,board_,{0,140,0,0});
    for(int k=0;k<6;k++){ const float3 m=c+u*(.68f-.27f*k)+n*.014f; const float half=(k==0?.62f:.30f+.42f*h01(seed,k)); quad(P,m-r*half-u*.035f,m+r*(k==0?half:half*.7f)-u*.035f,m-r*half+u*.035f,m+r*(k==0?half:half*.7f)+u*.035f,chalk,{0,230,0,0}); }
}
// a striped blind over a café, out from the wall
static void blind(const Wall&w,Geo&P,float u0,float u1,int seed){
    static const u8x4 AWN[4]={{158,34,40,255},{46,92,66,255},{214,150,48,255},{122,30,44,255}}; const u8x4 c=AWN[seed&3],pale={238,228,204,255};
    const float y=w.street((u0+u1)*.5f)+std::min(3.0f,w.s.gh-.15f),out=std::min(1.25f,w.width*.28f); const int m=std::max(2,int((u1-u0)/.5f));
    for(int k=0;k<m;k++){ const float p=lerpf(u0,u1,float(k)/m),q=lerpf(u0,u1,float(k+1)/m); const float3 A=w.at(p,y,.06f),B=w.at(q,y,.06f),C=w.at(p,y-.46f,out),D=w.at(q,y-.46f,out),hang=v3(0,-.2f,0); const u8x4 col=(k&1)?pale:c;
        both(P,A,B,C,D,col,cloth_); both(P,C+hang,D+hang,C,D,col,cloth_); }
}
// where the lane is wide enough: small tables along the front, people at them, the slate with the day's menu
static void terrace(CityGeo&O,const Wall&w,Geo&P,int seed){
    const int m=std::min(3,int((w.len-1.f)/2.3f)); if(m<1||tables>=120) return; const float from=(w.len-m*2.3f)*.5f;
    for(int k=0;k<m;k++){ const float u=from+(k+.5f)*2.3f; if(w.G.real->tarmac(w.at(u,0,1.2f).x,w.at(u,0,1.2f).z)<.3f) continue; const float3 p=w.at(u,w.street(u),.74f); square::table(P,p,v3(w.n.x,0,w.n.y),seed*11+k*5); tables++; count[3]++; }
    blind(w,P,from,from+m*2.3f,seed);
    const float u=from+m*2.3f*.5f; O.lamps.push_back({make_float4(w.at(u,w.street(u)+2.4f,1.0f),7),make_float4(v3(1.f,.66f,.34f)*30,0),make_float4(0,-1,0,-1)});
    const float s=std::max(.4f,from-.25f); slate(P,w.at(s,w.street(s)+.55f,.42f),v3(w.t.x,0,w.t.y),v3(w.n.x,0,w.n.y),.56f,.9f,.18f,seed);
}
static void shopSign(const Wall&w,Geo&P,Geo&E,int seed){
    const float u=w.len*.5f,wide=std::min(w.len-1.f,3.2f),high=wide/5.33f,y=w.street(u)+std::min(w.s.gh-.5f,2.75f); const float3 t=v3(w.t.x,0,w.t.y),n=v3(w.n.x,0,w.n.y);
    box(P,w.at(u,y,.06f),v3(wide+.1f,high+.1f,.1f),w.yaw(),DARK,DM); board(E,w.at(u,y,.125f),wide,high,along(n),v3(0,1,0),shopR(int(h01(seed,111)*19.99f)),{0,uint8_t(h01(seed,112)*255),40,0});
    if(h01(seed,113)<.6f) blind(w,P,std::max(.3f,u-wide*.5f-.2f),std::min(w.len-.3f,u+wide*.5f+.2f),seed);
    slate(P,w.at(.55f,w.street(.55f)+1.4f,.045f),t,n,.46f,.68f,0,seed+3);
}
static void people(const Wall&w,Geo&P,int seed){
    static const float3 SHIRT[7]={v3(.72f,.70f,.66f),v3(.10f,.22f,.44f),v3(.62f,.10f,.10f),v3(.78f,.56f,.16f),v3(.12f,.36f,.30f),v3(.70f,.34f,.42f),v3(.06f,.06f,.07f)};
    const float u=1.f+(w.len-2.f)*h01(seed,101); const float3 t=v3(w.t.x,0,w.t.y),n=v3(w.n.x,0,w.n.y);
    if(h01(seed,102)<.55f){ for(float s:{-.38f,.38f}){ const float3 p=w.at(u+s,w.street(u+s),.46f); pedestrian(P,p,normalize(t*(s<0?1.f:-1.f)+n*.25f),Posture::Stand,pack(SHIRT[int(h01(seed,int(s*9)+107)*6.99f)],255)); } }          // two stopped for a chat
    else { const float3 p=w.at(u,w.street(u),.42f); pedestrian(P,p,n,Posture::Stand,pack(SHIRT[int(h01(seed,103)*6.99f)],255)); }
}
// everything on one wall of a house that looks onto a lane. kind: 0 a house, 1 a shop the street already has, 2 a shop of the lane, dressed here
static void dress(const CityGrid& G,CityGeo&O,Geo&P,Geo&E,float2 a,float2 b,float base,float top,const Spec&s,int bays,float width,int kind,int seed){
    const float len=simd_distance(a,b); if(len<2.f||top-base<4.f) return; const float2 t=(b-a)/len;
    const Wall w={G,a,b,t,simd_make_float2(t.y,-t.x),len,base,top,width,std::max(1,bays),s}; count[0]++;
    const bool shop=kind>0; if(!shop) plinth(w,P,seed); else if(kind==2) shopSign(w,P,E,seed);
    if(h01(seed,1)<.5f) pipes(w,P,seed);
    if(h01(seed,2)<.62f) cables(w,P,seed);
    laundry(w,P,seed);
    for(float u=1.2f+3.f*h01(seed,3);u<len-.8f;u+=13.f) lantern(O,w,P,u);
    const bool cafe=width>4.3f&&len>5.f&&h01(seed,4)<(shop?.4f:.6f);
    if(cafe) terrace(O,w,P,seed);
    const float wide=len/w.bays;
    if(!shop) for(int k=0;k<w.bays;k++){ const float half=doorway(w,k); if(half<=0||half>.75f) continue; const float mid=(k+.5f)*wide;
        for(float side:{-1.f,1.f}){ const float u=mid+side*(half+.34f); if(u<.25f||u>len-.25f||h01(seed+k*3+int(side),5)>.45f) continue; const float2 q=a+t*u+w.n*.27f; const bool fl=h01(seed+k,6)<.55f; plant(O,fl?4:3,v3(q.x,w.street(u)-.02f,q.y),w.n,.75f+.4f*h01(seed+k,7),h01(seed+k,8)); count[2]++; }
        if(!cafe&&h01(seed+k,9)<.22f){ const float u=mid-half-.52f; if(u>.4f) slate(P,w.at(u,w.street(u)+1.45f,.045f),v3(t.x,0,t.y),v3(w.n.x,0,w.n.y),.46f,.68f,0,seed+k); } }
    else for(float u=.5f;u<len-.4f;u+=1.6f+2.f*h01(seed,int(u*7))) if(h01(seed+int(u*3),10)<.4f){ const float2 q=a+t*u+w.n*.27f; plant(O,h01(seed,int(u))<.5f?4:3,v3(q.x,w.street(u)-.02f,q.y),w.n,.7f+.35f*h01(seed,int(u*5)),h01(seed,int(u*11))); count[2]++; }
    if(!cafe&&len>3.6f&&h01(seed,11)<.2f){ const float u=std::clamp(wide*(1+int(h01(seed,12)*std::max(1,w.bays-1))),1.f,len-1.f); const float2 q=a+t*u+w.n*.02f; if(top-w.street(u)>6.6f){ plant(O,int(h01(seed,13)*2.99f),v3(q.x,w.street(u),q.y),w.n,.88f+.24f*h01(seed,14),h01(seed,15)); count[1]++;
        const float2 p=a+t*u+w.n*.24f; plant(O,3,v3(p.x,w.street(u)-.22f,p.y),w.n,.95f,.3f); } }
    if(!cafe&&width>2.6f&&len>3.f&&h01(seed,16)<.22f) people(w,P,seed);
}
}
