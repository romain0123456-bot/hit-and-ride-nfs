// What the rider sees round his clocks in the first-person view: two mirrors on stalks, a windscreen with a small fairing edge, fork caps, the brake fluid pot.
// Made once for every bike. Everything is placed as seen from that bike's own eyes, on a page 2000 x 1125 dots (the size of the owner's reference picture),
// and then pushed out to its real distance: so each bike gets the same picture, in true metres, and it leans, pitches and shakes with the bike.
#pragma once
#include "models.h"
#include "math.h"
#include "props.h"
#include <map>
namespace cockpit {
static constexpr int MIRROR_W=288, MIRROR_H=168;      // dots of one mirror's picture
static constexpr float SIDE=.12f, RISE=.045f, WIDE=.33f;          // where a mirror looks: that much outwards and up for each metre back, and half the width of what it shows at one metre
static constexpr u8x4 BLACK={17,18,20,255}, RUBBER={30,31,34,255}, ALLOY={178,181,186,255};
struct Page { float3 eye, f, r, u; float t;          // the eye of this bike, half tucked in, as the camera in camera.h has it at about 120 km/h
    Page(int bike){ Body b; b.bike=bike; b.speed=34; b.throttle=.8f; const float3 e=eyesOf(b); eye=v3(0,e.y,e.z-.10f); f=normalize(v3(0,-.237f,1)); r=v3(1,0,0); u=cross(f,r); t=tanf(43*float(M_PI)/180)/562.5f; }
    float3 at(float x,float y,float d) const { return eye+(f+r*((x-1000)*t)+u*((562.5f-y)*t))*d; } };          // d = metres ahead
static const float2 O2=simd_make_float2(0,0);
inline uint32_t vert(Geo&g,float3 p,float2 uv,u8x4 col,u8x4 mr){ Vtx v={}; v.p={p.x,p.y,p.z}; v.uv={uv.x,uv.y}; v.col=col; v.mr=mr; v.wt={255,0,0,0}; g.v.push_back(v); return uint32_t(g.v.size()-1); }
inline void quad(Geo&g,uint32_t a,uint32_t b,uint32_t c,uint32_t d){ g.i.insert(g.i.end(),{a,b,c,b,d,c}); }
// soft normals for everything from vertex v0 and index i0 on, all turned away from `inside` (or towards it)
inline void smooth(Geo&g,size_t v0,size_t i0,float3 inside,bool towards=false){
    std::vector<float3> n(g.v.size()-v0,v3(0,0,0)); auto P=[&](uint32_t i){ return v3(g.v[i].p.x,g.v[i].p.y,g.v[i].p.z); };
    for(size_t i=i0;i<g.i.size();i+=3){ const uint32_t a=g.i[i],b=g.i[i+1],c=g.i[i+2]; float3 k=cross(P(b)-P(a),P(c)-P(a)); const float3 o=(P(a)+P(b)+P(c))/3-inside; if((simd_dot(k,o)<0)!=towards) k=-k; for(uint32_t j:{a,b,c}) n[j-v0]+=k; }
    for(size_t i=v0;i<g.v.size();i++){ float3 k=n[i-v0]; const float l=length(k); k=l>1e-12f?k/l:v3(0,1,0); g.v[i].n={k.x,k.y,k.z}; } }
// a closed outline with rounded corners
inline std::vector<float2> rounded(const std::vector<float2>&c,float r){ std::vector<float2> o; const size_t n=c.size(); for(size_t i=0;i<n;i++){ const float2 p=c[i], a=p+simd_normalize(c[(i+n-1)%n]-p)*r, b=p+simd_normalize(c[(i+1)%n]-p)*r; for(int k=0;k<=5;k++){ const float s=k/5.f; o.push_back(a*((1-s)*(1-s))+p*(2*s*(1-s))+b*(s*s)); } } return o; }
// an arm with an oval section: p = its middle, h = half its height, thin = depth against height
inline void arm(Geo&g,const std::vector<float3>&p,const std::vector<float>&h,float thin,float3 up,u8x4 col,u8x4 mr){ const size_t v0=g.v.size(), i0=g.i.size(); const int S=12; float3 mid=v3(0,0,0);
    for(size_t i=0;i<p.size();i++){ const float3 d=normalize(p[std::min(i+1,p.size()-1)]-p[i?i-1:0]), w=normalize(cross(d,up)), q=cross(w,d); for(int k=0;k<S;k++){ const float a=k*6.2831853f/S; vert(g,p[i]+(q*cosf(a)+w*(sinf(a)*thin))*h[i],O2,col,mr); } if(i) for(int k=0;k<S;k++){ const uint32_t A=uint32_t(v0+(i-1)*S); quad(g,A+k,A+(k+1)%S,A+S+k,A+S+(k+1)%S); } }
    for(size_t i=v0;i<g.v.size();i++){ const size_t ring=(i-v0)/S; mid=p[ring]; const float3 q=v3(g.v[i].p.x,g.v[i].p.y,g.v[i].p.z); const float3 n=normalize(q-mid); g.v[i].n={n.x,n.y,n.z}; } (void)i0; }

inline void mirror(const Page&P,int side,Geo&shell,Geo&glass){          // side 0 = left, 1 = right
    const float s=side?1.f:-1.f, D=.70f; const float3 c=P.at(1000+s*443,737,D), out=normalize(c-P.eye), X=normalize(cross(P.u*simd_dot(out,P.f)-P.f*simd_dot(out,P.u),out)), Y=cross(out,X);          // it faces the eye, and its long side is level on the screen
    const float k=P.t*D*1.03f;
    auto pt=[](float x,float y){ return simd_make_float2(x,y); }; std::vector<float2> o=rounded({pt(-97,-17),pt(-62,-52),pt(64,-55),pt(99,-24),pt(67,42),pt(-8,56),pt(-52,45)},13); for(auto&q:o) q.x*=-s;          // drawn as the left one
    const int N=int(o.size()); auto put=[&](float2 q,float in,float back){ return c+X*(q.x*in*k)-Y*(q.y*in*k)+out*back; };
    const size_t v0=shell.v.size(), i0=shell.i.size(); const float ring[7][2]={{.22f,.052f},{.60f,.049f},{.88f,.034f},{1.f,.010f},{1.f,-.001f},{.975f,-.005f},{.935f,-.0045f}}; const u8x4 body={0,92,70,0};
    for(int i=0;i<7;i++) for(int j=0;j<N;j++) vert(shell,put(o[j],ring[i][0],ring[i][1]),O2,BLACK,body); const uint32_t hub=vert(shell,put(O2,0,.053f),O2,BLACK,body);
    for(int i=0;i<6;i++) for(int j=0;j<N;j++){ const uint32_t a=uint32_t(v0+i*N); quad(shell,a+j,a+(j+1)%N,a+N+j,a+N+(j+1)%N); } for(int j=0;j<N;j++) shell.i.insert(shell.i.end(),{hub,uint32_t(v0+j),uint32_t(v0+(j+1)%N)});
    smooth(shell,v0,i0,c+out*.014f);
    // the plate under the glass: it gives the glass its depth and its movement
    const float3 n=-out; { const uint32_t m=vert(shell,put(O2,0,.0008f),O2,BLACK,{0,200,0,0}); for(int j=0;j<N;j++) vert(shell,put(o[j],.945f,.0008f),O2,BLACK,{0,200,0,0}); for(int j=0;j<N;j++) shell.i.insert(shell.i.end(),{m,m+1+j,m+1+(j+1)%N}); for(uint32_t i=m;i<shell.v.size();i++) shell.v[i].n={n.x,n.y,n.z}; }
    { const u8x4 kind={uint8_t(side),0,0,uint8_t(side)}; auto uv=[&](float2 q){ return pt(.5f+q.x*.94f/200,.5f+(q.y-.5f)*.94f/112); }; const uint32_t m=vert(glass,put(O2,0,-.0012f),uv(O2),{255,0,0,0},kind); for(int j=0;j<N;j++) vert(glass,put(o[j],.94f,-.0012f),uv(o[j]),{0,0,0,0},kind); for(int j=0;j<N;j++) glass.i.insert(glass.i.end(),{m,m+1+j,m+1+(j+1)%N}); for(uint32_t i=m;i<glass.v.size();i++) glass.v[i].n={n.x,n.y,n.z}; }
    // its stalk: broad where it holds the mirror, then a bend down to the fairing
    auto A=[&](float x,float y,float d){ return P.at(1000+s*x,y,d); }; const float mm=P.t*.74f;
    arm(shell,{put(pt(-s*56,-4),1,.040f),put(pt(-s*84,-9),1,.032f),put(pt(-s*112,-3),1,.026f),A(306,752,.785f),A(282,760,.796f),A(252,768,.808f),A(214,775,.825f),A(176,780,.845f)},{12*mm,20*mm,21*mm,16*mm,13*mm,11.5f*mm,11*mm,13*mm},.62f,P.u,BLACK,{0,96,60,0});
    softBox(shell,A(214,778,.835f),v3(.050f,.022f,.034f),.45f,RUBBER,{0,140,0,0},12,8);
}
// half the width of the windscreen at each height of the page; below 780 only its two lower corners are left
inline float screenHalf(float y){ static const float T[][2]={{630,0},{632,26},{636,49},{642,76},{650,100},{660,122},{675,146},{700,172},{725,191},{745,206},{758,222},{770,243},{785,265},{800,283},{820,302},{838,298},{850,282}}; const int n=int(std::size(T)); if(y<=T[0][0]) return 0; for(int i=1;i<n;i++) if(y<=T[i][0]) return lerpf(T[i-1][1],T[i][1],(y-T[i-1][0])/(T[i][0]-T[i-1][0])); return T[n-1][1]; }
inline float3 screenAt(const Page&P,float u,float y){ const float x=u*screenHalf(y), a=fabsf(u), low=y<=780?y:780+(y-780)*sstep(.66f,.96f,a), v=std::clamp((low-630)/170.f,0.f,1.f), w=x/300; return P.at(1000+x,low,.815f+.15f*v-.20f*w*w); }
inline void windscreen(const Page&P,Geo&shell,Geo&glass){
    const size_t v0=glass.v.size(), i0=glass.i.size(); const int C=36; static const float Y[]={630.5f,632,634.5f,638,643,650,659,670,683,698,714,730,745,758,770,780,792,806,820,834,844,850}; const int R=int(std::size(Y));
    for(int i=0;i<R;i++) for(int j=0;j<=C;j++){ float u=j*2.f/C-1; u=sinf(u*1.5707963f); const float in=std::min({(1-fabsf(u))*screenHalf(Y[i]),(Y[i]-630)*1.0f,Y[i]>780?(850-Y[i])*1.2f:1e3f}); vert(glass,screenAt(P,u,Y[i]),simd_make_float2(u,Y[i]/1125),{uint8_t(std::clamp(in/60,0.f,1.f)*255),0,0,0},{0,0,0,2}); }
    for(int i=0;i+1<R;i++) for(int j=0;j<C;j++){ const uint32_t a=uint32_t(v0+i*(C+1)+j); quad(glass,a,a+1,a+C+1,a+C+2); } smooth(glass,v0,i0,P.eye,true);
    std::vector<float3> e; for(int i=40;i>=0;i--){ const float s=i/40.f; e.push_back(screenAt(P,-1,630.5f+219*s*s)); } for(int i=1;i<=40;i++){ const float s=i/40.f; e.push_back(screenAt(P,1,630.5f+219*s*s)); } tube(shell,e,.0021f,.0021f,8,{24,26,29,255},{0,46,255,0});
    for(float s:{-1.f,1.f}) for(float y:{772.f,806.f}){ const float3 q=screenAt(P,s*.90f,y)-P.f*.003f; softBox(shell,q,v3(.011f,.011f,.006f),.8f,ALLOY,{235,70,0,0},10,6); }          // its screws
}
// the edge of the fairing under the windscreen: black inside, a painted lip along the outside
inline void fairing(const Page&P,Geo&shell){
    struct K{ float x,y,d; }; static const K O[]={{120,781,.930f},{178,783,.920f},{226,793,.905f},{254,812,.890f},{268,844,.872f},{276,888,.850f},{281,940,.825f},{280,995,.795f},{268,1050,.765f},{240,1100,.735f}}, I[]={{112,792,.975f},{150,806,.985f},{172,830,.985f},{184,862,.975f},{190,900,.955f},{192,945,.925f},{190,995,.890f},{182,1045,.850f},{168,1095,.810f},{150,1140,.775f}}; const int n=int(std::size(O)), F=4;
    auto cr=[&](const K*k,float t){ const int i=std::min(int(t),n-2); const float f=t-i; auto g=[&](int j){ return k[std::clamp(j,0,n-1)]; }; auto q=[&](float a,float b,float c,float d){ return .5f*((2*b)+(c-a)*f+(2*a-5*b+4*c-d)*f*f+(3*b-a-3*c+d)*f*f*f); }; const K a=g(i-1),b=g(i),c=g(i+1),d=g(i+2); return K{q(a.x,b.x,c.x,d.x),q(a.y,b.y,c.y,d.y),q(a.d,b.d,c.d,d.d)}; };
    for(float s:{-1.f,1.f}){ const u8x4 paint={255,255,255,255}, pm={0,70,235,200}; const float across[]={0,.07f,.13f,.15f,.4f,.7f,1}; const int A=int(std::size(across)), T=(n-1)*F;
        for(int part=0;part<2;part++){ const int a0=part?3:0, a1=part?A-1:2; const size_t v0=shell.v.size(), i0=shell.i.size(); const int w=a1-a0+1; for(int i=0;i<=T;i++){ const K o=cr(O,float(i)/F), q=cr(I,float(i)/F); for(int j=a0;j<=a1;j++){ const float u=across[j], lift=part?0:.010f*sinf(u/.13f*3.1416f); vert(shell,P.at(1000+s*lerpf(o.x,q.x,u),lerpf(o.y,q.y,u),lerpf(o.d,q.d,u)-lift),O2,part?BLACK:paint,part?u8x4{0,150,0,0}:pm); } }
            for(int i=0;i<T;i++) for(int j=0;j+1<w;j++){ const uint32_t a=uint32_t(v0+i*w+j); quad(shell,a,a+1,a+w,a+w+1); } smooth(shell,v0,i0,P.eye,true); } }
}
// what sits on the top yoke: two fork caps with their adjusters, and the pot of brake fluid on the right
inline void controls(const Page&P,const BikeModel&B,Geo&g){
    auto k=[](u8x4 c){ return [c](int){ return c; }; }; auto R=[](float r,float y){ return simd_make_float2(r,y); }; const float3 stem=B.pivot;
    for(float s:{-1.f,1.f}){ const float3 c=stem+v3(s*.118f,.020f,-.030f); lathe(g,c,{R(.027f,-.030f),R(.029f,-.004f),R(.029f,.004f),R(.026f,.008f),R(.019f,.009f)},24,k({120,124,130,255}),{225,84,40,0}); lathe(g,c,{R(.019f,.009f),R(.018f,.013f),R(.011f,.014f),R(.010f,.019f),R(.0f,.019f)},20,k(ALLOY),{240,64,30,0});
        for(int i=0;i<6;i++){ const float a=i*1.0472f; softBox(g,c+v3(cosf(a)*.0235f,.0085f,sinf(a)*.0235f),v3(.0055f,.003f,.0055f),.9f,BLACK,{60,110,0,0},8,5); } }
    softBox(g,stem+v3(0,-.002f,-.026f),v3(.250f,.022f,.056f),.35f,RUBBER,{120,110,20,0},16,8);
    const float3 c=P.at(1250,856,(stem.z-P.eye.z)*.99f); const size_t pot=g.v.size(); const u8x4 cup={196,168,96,255}; lathe(g,c,{R(0,-.030f),R(.019f,-.029f),R(.022f,-.024f),R(.022f,.018f)},24,k(cup),{0,52,200,0});
    lathe(g,c,{R(.0235f,.014f),R(.0255f,.016f),R(.0255f,.031f),R(.023f,.034f),R(0,.0345f)},24,k(BLACK),{0,120,20,0}); for(int i=0;i<18;i++){ const float a=i*.349066f; softBox(g,c+v3(cosf(a)*.0255f,.0235f,sinf(a)*.0255f),v3(.0035f,.013f,.0035f),.7f,BLACK,{0,110,20,0},6,4); }
    const float small=std::min(1.f,.9f*(stem.z-P.eye.z)/(.39f-Page(0).eye.z)); for(size_t i=pot;i<g.v.size();i++){ auto&p=g.v[i].p; p={c.x+(p.x-c.x)*small,c.y+(p.y-c.y)*small,c.z+(p.z-c.z)*small}; }          // the same size on the screen on every bike
    tube(g,{c+v3(-.004f,-.020f,.012f),c+v3(-.030f,-.050f,.018f),stem+v3(.085f,.010f,.012f)},.006f,.006f,8,RUBBER,{160,100,0,0}); tube(g,{c+v3(0,-.030f,0),c+v3(.010f,-.052f,-.002f),c+v3(.030f,-.066f,-.010f)},.0055f,.005f,8,RUBBER,{0,130,0,0});
}
// The sports bike comes with mirrors (painted grey) and a windscreen nobody can see through: its rider gets a copy of the body without them.
inline Mesh withoutOwn(id<MTLDevice> dev,const std::string&root,const Mesh&whole){
    Mesh m; Geo g; if(!readGeo(cacheOf(root)+"/bike-sport-0-0-b.geo",g)) return m; struct P3{ float x,y,z; bool operator<(const P3&o) const { return x!=o.x?x<o.x:y!=o.y?y<o.y:z<o.z; } }; std::map<P3,uint32_t> spot; std::vector<uint32_t> up(g.v.size());
    for(uint32_t i=0;i<g.v.size();i++) up[i]=spot.insert({{g.v[i].p.x,g.v[i].p.y,g.v[i].p.z},i}).first->second; auto top=[&](uint32_t i){ while(up[i]!=i) i=up[i]=up[up[i]]; return i; };
    for(size_t i=0;i<g.i.size();i+=3) for(int k=1;k<3;k++){ const uint32_t a=top(g.i[i]), b=top(g.i[i+k]); if(a!=b) up[b]=a; }          // loose pieces
    std::vector<float3> lo(g.v.size(),v3(9,9,9)), hi(g.v.size(),v3(-9,-9,-9)); for(uint32_t i=0;i<g.v.size();i++){ const float3 p=v3(g.v[i].p.x,g.v[i].p.y,g.v[i].p.z); const uint32_t t=top(i); lo[t]=simd_min(lo[t],p); hi[t]=simd_max(hi[t],p); }
    std::vector<uint32_t> keep; for(size_t i=0;i<g.i.size();i+=3){ const uint32_t t=top(g.i[i]); const bool mirrors=lo[t].y>.89f&&lo[t].z>.54f&&hi[t].z<.73f&&std::max(lo[t].x,-hi[t].x)>.08f, screen=hi[t].y>1.12f&&lo[t].z>.48f; if(!mirrors&&!screen) keep.insert(keep.end(),{g.i[i],g.i[i+1],g.i[i+2]}); }
    g.i.swap(keep); m=upload(dev,g); m.base=whole.base; m.nor=whole.nor; m.arm=whole.arm; return m; }
inline std::vector<Cockpit> build(id<MTLDevice> dev,const Models&M,const std::string&root){          // needs RIG
    std::vector<Cockpit> o; for(size_t i=0;i<M.bike.size();i++){ const Page P{int(i)}; Geo shell,bars,glass; for(int side=0;side<2;side++) mirror(P,side,shell,glass); windscreen(P,shell,glass); fairing(P,shell); controls(P,M.bike[i],bars); Cockpit c; c.shell=upload(dev,shell); c.bars=upload(dev,bars); c.glass=upload(dev,glass); if(i==1) c.own=withoutOwn(dev,root,M.bike[i].part[0][0]); o.push_back(c); } return o; }
}
