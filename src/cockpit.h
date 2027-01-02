// What the rider sees round his clocks in the first-person view, only what his bike really has (see build below): two mirrors on stalks, on some a windscreen with a small fairing edge, fork caps, the brake fluid pot,
// and the handlebar: ribbed grips with their weights, switch blocks, levers, cables, and the rider's gloved hands on them.
// Made once for every bike. Everything is placed as seen from that bike's own eyes, on a page 2000 x 1125 dots (the size of the owner's reference picture),
// and then pushed out to its real distance: so each bike gets the same picture, in true metres, and it leans, pitches and shakes with the bike.
#pragma once
#include "models.h"
#include "math.h"
#include "props.h"
#include <map>
#include <array>
namespace cockpit {
static constexpr int MIRROR_W=288, MIRROR_H=168;      // dots of one mirror's picture
static const float3 SHOULDER=simd_make_float3(.40f,-.35f,-.03f);          // where the rider's shoulders are held, seen from the camera: to the side, up, ahead (metres)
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

inline void mirror(const Page&P,int side,Geo&shell,Geo&glass,const float3*foot){          // side 0 = left, 1 = right; foot = where its stalk is clamped on the handlebar (none: it stands on the fairing)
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
    // its stalk: a thin rod down to a clamp on the handlebar, or broad where it holds the mirror, then a bend down to the fairing
    if(foot){ const float3 root=*foot, neck=put(pt(-s*34,16),1,.043f), mid=(root+neck)*.5f+v3(s*.022f,0,.012f); tube(shell,{root,root+v3(s*.004f,.028f,.006f),mid,neck},.0062f,.0070f,10,BLACK,{210,80,0,0}); softBox(shell,root,v3(.022f,.022f,.024f),.6f,BLACK,{200,80,0,0},10,6); return; }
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
inline void controls(const Page&P,const BikeModel&B,Geo&g,bool fluid){
    auto k=[](u8x4 c){ return [c](int){ return c; }; }; auto R=[](float r,float y){ return simd_make_float2(r,y); }; const float3 stem=B.pivot;
    for(float s:{-1.f,1.f}){ const float3 c=stem+v3(s*.118f,.020f,-.030f); lathe(g,c,{R(.027f,-.030f),R(.029f,-.004f),R(.029f,.004f),R(.026f,.008f),R(.019f,.009f)},24,k({120,124,130,255}),{225,84,40,0}); lathe(g,c,{R(.019f,.009f),R(.018f,.013f),R(.011f,.014f),R(.010f,.019f),R(.0f,.019f)},20,k(ALLOY),{240,64,30,0});
        for(int i=0;i<6;i++){ const float a=i*1.0472f; softBox(g,c+v3(cosf(a)*.0235f,.0085f,sinf(a)*.0235f),v3(.0055f,.003f,.0055f),.9f,BLACK,{60,110,0,0},8,5); } }
    softBox(g,stem+v3(0,-.002f,-.026f),v3(.250f,.022f,.056f),.35f,RUBBER,{120,110,20,0},16,8);
    if(!fluid) return;          // the touring bike has its fluid in the brake lever's own housing
    const float3 c=P.at(1250,856,(stem.z-P.eye.z)*.99f); const size_t pot=g.v.size(); const u8x4 cup={196,168,96,255}; lathe(g,c,{R(0,-.030f),R(.019f,-.029f),R(.022f,-.024f),R(.022f,.018f)},24,k(cup),{0,52,200,0});
    lathe(g,c,{R(.0235f,.014f),R(.0255f,.016f),R(.0255f,.031f),R(.023f,.034f),R(0,.0345f)},24,k(BLACK),{0,120,20,0}); for(int i=0;i<18;i++){ const float a=i*.349066f; softBox(g,c+v3(cosf(a)*.0255f,.0235f,sinf(a)*.0255f),v3(.0035f,.013f,.0035f),.7f,BLACK,{0,110,20,0},6,4); }
    const float small=std::min(1.f,.9f*(stem.z-P.eye.z)/(.39f-Page(0).eye.z)); for(size_t i=pot;i<g.v.size();i++){ auto&p=g.v[i].p; p={c.x+(p.x-c.x)*small,c.y+(p.y-c.y)*small,c.z+(p.z-c.z)*small}; }          // the same size on the screen on every bike
    tube(g,{c+v3(-.004f,-.020f,.012f),c+v3(-.030f,-.050f,.018f),stem+v3(.085f,.010f,.012f)},.006f,.006f,8,RUBBER,{160,100,0,0}); tube(g,{c+v3(0,-.030f,0),c+v3(.010f,-.052f,-.002f),c+v3(.030f,-.066f,-.010f)},.0055f,.005f,8,RUBBER,{0,130,0,0});
}
// ---------------------------------------------------------------- the hands, the grips and everything on the bar
enum { LEATHER=25, SHELL=26, ACCENT=27, THREAD=28 };          // what the rider's shader paints on his made gloves (Vtx.mr.w, as outfit.mm has it for the suit)
static const float BIG=1.18f;          // thick gloves and fat grips, as close to the eye as these are: drawn a little larger than life
// One grip seen by its own measures: x outwards along the bar, y up, z ahead, from the middle of the grip (metres). s = -1 left, 1 right
struct Hold { float3 o,a,u,f; float s; float3 at(float3 p) const { return o+(a*p.x+u*p.y+f*p.z)*BIG; } float3 way(float3 p) const { return a*p.x+u*p.y+f*p.z; } };
inline Hold holdOf(float3 o,float s){ Hold h; h.o=o; h.s=s; h.a=normalize(v3(s,-.035f,-.13f)); h.f=normalize(cross(h.a,v3(0,s,0))); if(h.f.z<0) h.f=-h.f; h.u=normalize(cross(h.f,h.a)); if(h.u.y<0) h.u=-h.u; return h; }
static const float GRIP_R=.0165f;
// What was built in a grip's own measures, from vertex v0 and index i0 on, is put on its grip; the left side is a mirror, so its triangles turn round
inline void place(Geo&g,size_t v0,size_t i0,const Hold&h){ for(size_t i=v0;i<g.v.size();i++){ Vtx&v=g.v[i]; const float3 p=h.at(v3(v.p.x,v.p.y,v.p.z)), n=normalize(h.way(v3(v.n.x,v.n.y,v.n.z))); v.p={p.x,p.y,p.z}; v.n={n.x,n.y,n.z}; }
    if(dot(cross(h.a,h.u),h.f)<0) for(size_t i=i0;i+2<g.i.size();i+=3) std::swap(g.i[i+1],g.i[i+2]); }
// A smooth limb through points: wide = half its width along `across`, thick = half its thickness, sq = squareness of its section (1 round). Closed and rounded at both ends
inline void limb(Geo&g,const std::vector<float3>&P,const std::vector<float>&wide,const std::vector<float>&thick,float3 across,float sq,int seg,int fine,u8x4 col,u8x4 mr){
    const int n=int(P.size()); std::vector<float3> p; std::vector<float2> r;
    for(int i=0;i+1<n;i++) for(int k=0;k<fine+(i+2==n);k++){ const float f=float(k)/fine; const float3 a=P[std::max(i-1,0)], b=P[i], c=P[i+1], d=P[std::min(i+2,n-1)]; p.push_back((b*2+(c-a)*f+(a*2-b*5+c*4-d)*(f*f)+(b*3-a-c*3+d)*(f*f*f))*.5f); r.push_back(simd_make_float2(lerpf(wide[i],wide[i+1],f),lerpf(thick[i],thick[i+1],f))); }
    for(int e=0;e<2;e++){ const size_t at=e?p.size()-1:0; const float3 q=p[at], d=normalize(q-p[e?at-1:1]); const float2 s=r[at]; for(int k=1;k<=3;k++){ const float a=k*.5236f, c=k==3?.04f:cosf(a); const float3 x=q+d*(sinf(a)*std::min(s.x,s.y)*.9f); if(e){ p.push_back(x); r.push_back(s*c); } else { p.insert(p.begin(),x); r.insert(r.begin(),s*c); } } }
    const size_t v0=g.v.size(), i0=g.i.size(); const int m=int(p.size()); auto pw=[](float x,float k){ return copysignf(powf(fabsf(x),k),x); };
    for(int i=0;i<m;i++){ const float3 d=normalize(p[std::min(i+1,m-1)]-p[std::max(i-1,0)]), w=normalize(across-d*dot(across,d)), t=cross(d,w); for(int k=0;k<seg;k++){ const float a=k*6.2831853f/seg; vert(g,p[i]+w*(pw(cosf(a),sq)*r[i].x)+t*(pw(sinf(a),sq)*r[i].y),O2,col,mr); } if(i){ const uint32_t A=uint32_t(v0+(i-1)*seg); for(int k=0;k<seg;k++) quad(g,A+k,A+(k+1)%seg,A+seg+k,A+seg+(k+1)%seg); } }
    std::vector<float3> N(g.v.size()-v0,v3(0,0,0)); auto V=[&](uint32_t i){ return v3(g.v[i].p.x,g.v[i].p.y,g.v[i].p.z); };
    for(size_t i=i0;i<g.i.size();i+=3){ const uint32_t a=g.i[i],b=g.i[i+1],c=g.i[i+2]; float3 k=cross(V(b)-V(a),V(c)-V(a)); const size_t ring=(a-v0)/seg; if(dot(k,(V(a)+V(b)+V(c))/3-(p[ring]+p[std::min(ring+1,size_t(m-1))])*.5f)<0) k=-k; for(uint32_t j:{a,b,c}) N[j-v0]+=k; }
    for(size_t i=v0;i<g.v.size();i++){ const float l=length(N[i-v0]); const float3 k=l>1e-14f?N[i-v0]/l:v3(0,1,0); g.v[i].n={k.x,k.y,k.z}; } }
// a point round the bar: x along it, r from its middle line, a = from straight up towards the front (degrees)
inline float3 round_(float x,float r,float a){ const float t=a*0.01745329f; return v3(x,cosf(t)*r,sinf(t)*r); }
// A gloved hand closed round its grip, thumb underneath, the first finger out on the lever. Built in the grip's own measures
inline void hand(Geo&g){
    const u8x4 col={20,21,23,255}; const u8x4 leather={0,128,20,LEATHER}, shell={40,60,190,SHELL}, accent={0,100,60,ACCENT}, thread={0,180,0,THREAD}; const float3 X=v3(1,0,0); const float r=GRIP_R;
    // the back of the hand and the palm, from the wrist to the knuckles
    limb(g,{v3(.008f,.031f,-.064f),v3(.006f,.038f,-.044f),v3(.003f,.039f,-.022f),v3(.001f,.035f,-.002f),v3(.001f,.029f,.010f)},{.028f,.032f,.039f,.043f,.040f},{.022f,.018f,.015f,.012f,.009f},X,.65f,18,3,col,leather);
    limb(g,{v3(.004f,.020f,-.036f),v3(.002f,.020f,-.016f),v3(.002f,.018f,.004f)},{.030f,.036f,.035f},{.013f,.010f,.006f},X,.7f,12,2,col,leather);          // heel of the palm, on the grip
    // four fingers over the top and down the front; the first one reaches for the lever
    const float where[4]={-.0305f,-.0100f,.0110f,.0310f}, fat[4]={.0108f,.0112f,.0106f,.0096f};
    for(int i=0;i<4;i++){ const float x=where[i], t=fat[i]; std::vector<float3> p; if(i==0) p={v3(x*.9f,.033f,-.008f),round_(x,r+.019f,24),round_(x,r+.026f,50),round_(x,r+.032f,72),round_(x,r+.040f,88),round_(x,r+.043f,104),round_(x,r+.038f,116)};
        else p={v3(x*.9f,.031f,-.008f),round_(x,r+.017f,22),round_(x,r+.015f,56),round_(x,r+.012f,88),round_(x,r+.011f,124),round_(x,r+.009f,158),round_(x,r+.008f,190)};
        limb(g,p,{t*.96f,t*1.06f,t*.90f,t*.98f,t*.84f,t*.88f,t*.72f},{t*.90f,t*1.04f,t*.82f,t*.92f,t*.78f,t*.82f,t*.66f},X,.88f,12,3,col,leather);
        // a leather pad over each first joint, and the stitched piping along both sides of the finger
        limb(g,{p[1]*.45f+p[2]*.55f+normalize(v3(0,p[2].y,p[2].z))*(t*.62f),p[2]+normalize(v3(0,p[2].y,p[2].z))*(t*.66f),p[2]*.5f+p[3]*.5f+normalize(v3(0,p[3].y,p[3].z))*(t*.62f)},{t*.52f,t*.62f,t*.48f},{t*.28f,t*.36f,t*.26f},X,.7f,8,2,col,i==3?accent:shell);
        for(float side:{-1.f,1.f}){ std::vector<float3> s; for(size_t k=1;k<p.size();k++){ const float3 out=normalize(v3(0,p[k].y,p[k].z)); s.push_back(p[k]+v3(side*t*.62f,0,0)+out*(t*(k==6?.42f:.62f))); } tube(g,s,.00075f,.00075f,4,col,thread); } }
    // the thumb: down the inner side and under the grip
    { const std::vector<float3> p={v3(-.022f,.031f,-.046f),v3(-.041f,.017f,-.033f),v3(-.046f,-.008f,-.018f),v3(-.037f,-.024f,-.001f),v3(-.018f,-.028f,.012f),v3(-.002f,-.027f,.017f)};
      limb(g,p,{.017f,.0155f,.0125f,.0118f,.0102f,.0092f},{.015f,.014f,.0115f,.0108f,.0096f,.0086f},v3(0,0,1),.85f,12,3,col,leather); tube(g,{p[0]+v3(-.004f,.014f,0),p[1]+v3(-.010f,.010f,0),p[2]+v3(-.012f,.002f,0),p[3]+v3(-.010f,-.004f,-.003f)},.0008f,.0008f,5,col,thread); }
    // the moulded guard over the knuckles: one shell with a dome for each finger, and a rider's-colour insert along its back edge
    { const size_t v0=g.v.size(), i0=g.i.size(); const int U=30, V=9;
      for(int j=0;j<=V;j++){ const float v=float(j)/V; for(int i=0;i<=U;i++){ const float u=float(i)/U*2-1, x=.001f+u*.044f;
          const float y=lerpf(lerpf(.0515f,.0495f,std::min(v*2,1.f)),.033f,std::max(v*2-1,0.f)), z=-.024f+v*.040f-u*u*.004f;          // the back of the hand it lies on
          float dome=0; for(int k=0;k<4;k++){ const float d=(x-where[k])/.0092f; dome=std::max(dome,sqrtf(std::max(0.f,1-d*d))); }
          const float rim=std::min({1.f,(1-fabsf(u))*6,v*5,(1-v)*4}), h=.0012f+rim*(.0028f+.0062f*dome*std::max(0.f,1-powf((v-.62f)/.40f,2)));
          vert(g,v3(x,y+h*.93f-(1-rim)*.003f-u*u*.005f,z+h*.36f),O2,col,shell); } }
      for(int j=0;j<V;j++) for(int i=0;i<U;i++){ const uint32_t a=uint32_t(v0+j*(U+1)+i); quad(g,a,a+1,a+U+1,a+U+2); } smooth(g,v0,i0,v3(0,0,0)); }
    tube(g,{v3(-.039f,.047f,-.025f),v3(-.022f,.0550f,-.027f),v3(0,.0565f,-.028f),v3(.022f,.0540f,-.027f),v3(.041f,.045f,-.025f)},.0015f,.0015f,8,col,accent);
    // the seams on the back of the hand, and a badge
    for(float x:{-.020f,.001f,.021f}) tube(g,{v3(x*.45f+.007f,.0545f,-.056f),v3(x*.8f+.003f,.0548f,-.041f),v3(x,.0530f,-.027f)},.0009f,.0009f,5,col,thread);
    limb(g,{v3(.010f,.0565f,-.045f),v3(.022f,.0555f,-.037f),v3(.031f,.0520f,-.031f)},{.0055f,.008f,.0055f},{.0016f,.002f,.0016f},v3(.7f,0,-.7f),.45f,12,3,col,accent);
}
// The glove's gauntlet, over the end of the sleeve, as the arm lies in the model (arms out sideways, centimetres). Each ring is measured on the sleeve itself:
// its back edge tucks inside it, so no gap can show, and each point bends with the sleeve point under it.
inline void gauntlet(Geo&g,const Geo&sleeve,int fore,int hand_,float sx){          // sx = which arm: 1 the model's left one, -1 its right one
    const float cy=141.2f, cz=-4.1f; const int N=28;          // the middle of the thinned sleeve, and points round a ring
    std::vector<std::array<uint32_t,3>> near; for(size_t i=0;i+2<sleeve.i.size();i+=3){ const std::array<uint32_t,3> t={sleeve.i[i],sleeve.i[i+1],sleeve.i[i+2]}; float lo=1e9f, hi=-1e9f; for(uint32_t k:t){ const auto&p=sleeve.v[k].p; if(p.y>120){ lo=std::min(lo,p.x*sx); hi=std::max(hi,p.x*sx); } } if(hi>50&&lo<66) near.push_back(t); }
    auto P=[&](uint32_t i){ return v3(sleeve.v[i].p.x,sleeve.v[i].p.y,sleeve.v[i].p.z); };
    auto skin=[&](float x,float a){ const float3 o=v3(sx*x,cy,cz), d=v3(0,sinf(a),cosf(a)); float far=0;          // how far out the sleeve reaches that way
        for(auto&t:near){ const float3 A=P(t[0]), e=P(t[1])-A, f=P(t[2])-A, h=cross(d,f); const float det=dot(e,h); if(fabsf(det)<1e-7f) continue; const float3 q=o-A, k=cross(q,e); const float u=dot(q,h)/det, v=dot(d,k)/det, l=dot(f,k)/det; if(u>=-.01f&&v>=-.01f&&u+v<=1.02f&&l>far&&l<9) far=l; } return far; };
    float under[2][N]; for(int k=0;k<N;k++){ const float a=k*6.2831853f/N; under[0][k]=under[1][k]=0; for(float x=54;x<=57;x+=.5f) under[0][k]=std::max(under[0][k],skin(x,a)); for(float x=57;x<=63.5f;x+=.5f) under[1][k]=std::max(under[1][k],skin(x,a)); }          // the fattest of each stretch
    // the outer face of the leather: just off the sleeve at first, then round the wrist in its own shape
    auto face=[&](float x,int k){ const float a=k*6.2831853f/N; auto oval=[&](float w,float h){ return 1/sqrtf(powf(cosf(a)/w,2)+powf(sinf(a)/h,2)); };
        const float back=lerpf(under[0][k],under[1][k],sstep(55,60,x))+.34f, wrist=x<68.5f?oval(4.3f,3.8f):x<70?lerpf(oval(4.3f,3.8f),oval(3.8f,3.0f),(x-68.5f)/1.5f):lerpf(oval(3.8f,3.0f),oval(3.2f,2.4f),(x-70)/1.2f);
        return x<64?std::max(back,skin(x,a)+.22f):lerpf(std::max(under[1][k]+.34f,oval(4.3f,3.8f)),wrist,sstep(64,68.5f,x)); };
    auto tie=[&](Vtx&v){ const float x=fabsf(v.p.x), w=sstep(65,71,x); if(x>=63.5f){ v.jn={uint8_t(fore),uint8_t(hand_),0,0}; v.wt={uint8_t(255-uint8_t(w*255)),uint8_t(w*255),0,0}; return; }
        float best=1e9f; const float3 at=v3(v.p.x,v.p.y,v.p.z); for(auto&t:near) for(uint32_t i:t){ const float3 d=P(i)-at; const float l=dot(d,d); if(l<best){ best=l; v.jn=sleeve.v[i].jn; v.wt=sleeve.v[i].wt; } } };
    // one band: {how far along the arm, how far off the face of the leather}
    auto ring=[&](const std::vector<float2>&X,int kind){ const size_t v0=g.v.size(), i0=g.i.size(); const u8x4 mr={0,124,20,uint8_t(kind)};
        for(auto&q:X) for(int k=0;k<N;k++){ const float a=k*6.2831853f/N, r=face(q.x,k)+q.y; vert(g,v3(sx*q.x,cy+sinf(a)*r,cz+cosf(a)*r),O2,{20,21,23,255},mr); }
        for(size_t i=0;i+1<X.size();i++){ const uint32_t A=uint32_t(v0+i*N); for(int k=0;k<N;k++) quad(g,A+k,A+(k+1)%N,A+N+k,A+N+(k+1)%N); }
        smooth(g,v0,i0,v3(sx*(X.front().x+X.back().x)*.5f,cy,cz)); for(size_t i=v0;i<g.v.size();i++) tie(g.v[i]); };
    auto at=[](float x,float off){ return simd_make_float2(x,off); };
    ring({at(55.6f,-.62f),at(54.8f,0),at(56,0),at(58,0),at(60,0),at(62,0),at(64,0),at(65.5f,0),at(68.5f,0),at(70,0),at(71.2f,0)},LEATHER);
    ring({at(54.9f,-.05f),at(55.1f,.22f),at(56.1f,.2f),at(56.4f,-.02f)},ACCENT);          // the bound edge
    ring({at(64.6f,-.05f),at(65,.42f),at(67.8f,.4f),at(68.2f,-.05f)},LEATHER);          // the wrist strap
    ring({at(66,.48f),at(66.6f,.48f)},ACCENT); ring({at(58,.07f),at(59,.07f)},THREAD); ring({at(59.6f,.07f),at(60.1f,.07f)},THREAD);
    const size_t b=g.v.size(); softBox(g,v3(sx*66.4f,cy+face(66.4f,N/4)+.4f,cz),v3(2.8f,.8f,2.8f),.5f,{20,21,23,255},{40,60,190,uint8_t(SHELL)},8,6); for(size_t i=b;i<g.v.size();i++) tie(g.v[i]);          // the strap's tab
}
// a switch block, a lever on its perch, a ribbed rubber grip with its weight, the bar back to the yoke and the cables to the middle. Everything turns with the fork
inline void handlebar(Geo&g,const Hold&h,float3 stem){
    const u8x4 rubber={13,13,14,255}, plastic={20,21,24,255}, satin={34,36,41,255}, alloy={168,172,178,255}, dark={70,74,80,255}; const u8x4 soft={0,190,0,0}, skin={10,105,60,0}, metal={215,82,30,0}, anod={190,92,40,0}; const float s=h.s, r=GRIP_R; const float3 X=v3(1,0,0);
    const size_t v0=g.v.size(), i0=g.i.size();
    // round things lie along the bar: turned on a lathe upright, then laid down
    auto turned=[&](const std::vector<float2>&prof,int seg,u8x4 c,u8x4 m){ const size_t b=g.v.size(), t=g.i.size(); lathe(g,v3(0,0,0),prof,seg,[c](int){ return c; },m); for(size_t i=b;i<g.v.size();i++){ auto&p=g.v[i].p; auto&n=g.v[i].n; p={p.y,p.x,p.z}; n={n.y,n.x,n.z}; } for(size_t i=t;i+2<g.i.size();i+=3) std::swap(g.i[i+1],g.i[i+2]); };
    auto R=[](float rad,float x){ return simd_make_float2(rad,x); };
    { std::vector<float2> p={R(.012f,-.064f),R(.0235f,-.063f),R(.0235f,-.0585f),R(r,-.0575f)}; for(float x=-.055f;x<.055f;x+=.0095f){ p.push_back(R(r,x)); p.push_back(R(r+.0013f,x+.0016f)); p.push_back(R(r+.0013f,x+.0055f)); p.push_back(R(r,x+.0070f)); } p.push_back(R(r,.064f)); p.push_back(R(.0185f,.065f)); turned(p,16,rubber,soft); }
    turned({R(.0165f,.065f),R(.0200f,.067f),R(.0208f,.069f),R(.0208f,.084f),R(.0185f,.089f),R(.010f,.092f),R(0,.0925f)},20,dark,metal);          // the weight at the end
    turned({R(.0212f,.071f),R(.0214f,.0735f),R(.0212f,.076f)},20,alloy,metal);
    turned({R(.0135f,-.066f),R(.0155f,-.064f),R(.0155f,-.058f)},16,alloy,metal);
    // the switch block, its back face towards the rider
    auto slab=[&](float3 c,float3 size,float e,u8x4 col,u8x4 m){ const bool big=size.y>.02f; softBox(g,c,size,e,col,m,big?14:10,big?8:5); };
    slab(v3(-.082f,.001f,-.002f),v3(.036f,.050f,.048f),.40f,plastic,skin); slab(v3(-.082f,.027f,-.002f),v3(.030f,.008f,.036f),.45f,plastic,{0,140,30,0});
    slab(v3(-.082f,.001f,-.002f),v3(.0375f,.0025f,.0495f),.40f,{4,4,5,255},soft);          // the split between its halves
    auto button=[&](float x,float y,float w,float hi,u8x4 col){ slab(v3(x,y,-.0255f),v3(w+.004f,hi+.004f,.005f),.5f,{6,6,7,255},soft); slab(v3(x,y,-.0285f),v3(w,hi,.007f),.55f,col,{0,80,120,0}); };
    const u8x4 red={205,22,14,255}, yellow={235,176,20,255}, grey={128,134,142,255}, white={215,218,222,255};
    if(s>0){ button(-.083f,.013f,.017f,.015f,red); button(-.083f,-.012f,.012f,.010f,grey); slab(v3(-.083f,.0325f,-.006f),v3(.018f,.006f,.014f),.5f,red,{0,80,120,0}); }          // the kill switch
    else   { button(-.087f,.013f,.010f,.008f,grey); button(-.075f,.013f,.007f,.008f,white); button(-.081f,-.001f,.018f,.007f,grey); button(-.081f,-.015f,.012f,.011f,yellow); slab(v3(-.083f,.0325f,-.006f),v3(.014f,.005f,.010f),.5f,yellow,{0,80,120,0}); }
    // the lever: a clamp on the bar, a pivot ahead of it, and the blade out in front of the fingers
    turned({R(.0150f,-.122f),R(.0185f,-.119f),R(.0185f,-.106f),R(.0150f,-.103f)},18,satin,anod);
    limb(g,{v3(-.112f,0,.010f),v3(-.106f,.001f,.030f),v3(-.094f,.002f,.046f)},{.0085f,.0080f,.0075f},{.0095f,.0085f,.0075f},X,.5f,10,3,satin,anod);
    limb(g,{v3(-.096f,.003f,.048f),v3(-.066f,.001f,.061f),v3(-.036f,-.003f,.065f),v3(-.004f,-.006f,.064f),v3(.028f,-.009f,.058f),v3(.046f,-.010f,.052f)},{.0068f,.0060f,.0048f,.0045f,.0046f,.0054f},{.0090f,.0080f,.0066f,.0064f,.0064f,.0068f},v3(0,0,1),.7f,10,4,alloy,metal);
    for(float y:{.0105f,-.0105f}){ tube(g,{v3(-.094f,y*.8f,.046f),v3(-.094f,y,.046f)},.0052f,.0052f,10,alloy,metal); tube(g,{v3(-.094f,y,.046f),v3(-.094f,y*1.25f,.046f)},.0030f,.0020f,6,dark,metal); }          // its pin
    slab(v3(-.1135f,.019f,-.004f),v3(.007f,.006f,.007f),.6f,alloy,metal); slab(v3(-.1135f,-.019f,-.004f),v3(.007f,.006f,.007f),.6f,alloy,metal);          // the clamp screws
    if(s>0) limb(g,{v3(-.125f,.012f,.026f),v3(-.108f,.014f,.030f),v3(-.090f,.012f,.036f)},{.010f,.011f,.009f},{.010f,.011f,.009f},v3(0,0,1),.7f,14,3,satin,anod);          // the brake's master cylinder
    else turned({R(.0165f,-.134f),R(.0175f,-.131f),R(.0175f,-.126f),R(.0150f,-.123f)},14,plastic,skin);
    place(g,v0,i0,h);
    // the bar: from the clamp on the yoke out to the grip
    const float3 in=h.at(v3(-.135f,0,0)), end=h.at(v3(-.062f,0,0)), root=stem+v3(s*.062f,.040f,-.012f), over=stem+v3(s*.120f,.058f,-.030f), bend=over+(in-over)*.55f+v3(0,.004f,0);
    if(end.y-stem.y<.06f){ const float3 fork=stem+v3(s*.118f,.018f,-.030f), out=normalize(end-fork);          // bars this low are clip-ons: straight from a collar round each fork tube
        limb(g,{fork+out*.018f,fork+(end-fork)*.5f,end},{.0150f,.0145f,.0140f},{.0150f,.0145f,.0140f},v3(0,0,1),1,12,4,satin,anod);
        tube(g,{fork-v3(0,.016f,0),fork+v3(0,.014f,0)},.0340f,.0340f,18,dark,metal); limb(g,{fork+out*.022f,fork+out*.056f},{.0200f,.0185f},{.0200f,.0185f},v3(0,0,1),1,14,2,dark,metal); }
    else { limb(g,{root,over,bend,in,end},{.0140f,.0135f,.0132f,.0132f,.0132f},{.0140f,.0135f,.0132f,.0132f,.0132f},v3(0,0,1),1,12,4,satin,anod);
        limb(g,{root+(over-root)*.2f,root+(over-root)*.75f},{.0175f,.0175f},{.0175f,.0175f},v3(0,0,1),1,14,2,dark,metal); }
    // cables and hose: forward from the controls, then down to the middle, under the mirrors and behind the clocks
    auto cable=[&](float3 a,float3 b,float3 c,float3 d,float w,u8x4 col){ std::vector<float3> p; for(int i=0;i<=14;i++){ const float t=i/14.f, q=1-t; p.push_back(a*(q*q*q)+b*(3*q*q*t)+c*(3*q*t*t)+d*(t*t*t)); } tube(g,p,w,w,6,col,{10,95,90,0}); };
    cable(h.at(v3(-.090f,-.012f,.020f)),h.at(v3(-.125f,-.015f,.095f)),stem+v3(s*.150f,.050f,.130f),stem+v3(s*.045f,-.060f,.060f),.0036f,plastic);
    cable(h.at(v3(-.118f,.004f,.026f)),h.at(v3(-.150f,.020f,.110f)),stem+v3(s*.105f,.085f,.105f),stem+v3(s*.030f,-.020f,.075f),s>0?.0044f:.0030f,s>0?u8x4{8,8,9,255}:dark);
}
// The sports bike comes with mirrors (painted grey) and a windscreen nobody can see through: its rider gets a copy of the body without them.
inline Mesh withoutOwn(id<MTLDevice> dev,const std::string&root,const Mesh&whole){
    Mesh m; Geo g; if(!readGeo(cacheOf(root)+"/bike-sport-0-0-b.geo",g)) return m; struct P3{ float x,y,z; bool operator<(const P3&o) const { return x!=o.x?x<o.x:y!=o.y?y<o.y:z<o.z; } }; std::map<P3,uint32_t> spot; std::vector<uint32_t> up(g.v.size());
    for(uint32_t i=0;i<g.v.size();i++) up[i]=spot.insert({{g.v[i].p.x,g.v[i].p.y,g.v[i].p.z},i}).first->second; auto top=[&](uint32_t i){ while(up[i]!=i) i=up[i]=up[up[i]]; return i; };
    for(size_t i=0;i<g.i.size();i+=3) for(int k=1;k<3;k++){ const uint32_t a=top(g.i[i]), b=top(g.i[i+k]); if(a!=b) up[b]=a; }          // loose pieces
    std::vector<float3> lo(g.v.size(),v3(9,9,9)), hi(g.v.size(),v3(-9,-9,-9)); for(uint32_t i=0;i<g.v.size();i++){ const float3 p=v3(g.v[i].p.x,g.v[i].p.y,g.v[i].p.z); const uint32_t t=top(i); lo[t]=simd_min(lo[t],p); hi[t]=simd_max(hi[t],p); }
    std::vector<uint32_t> keep; for(size_t i=0;i<g.i.size();i+=3){ const uint32_t t=top(g.i[i]); const bool mirrors=lo[t].y>.89f&&lo[t].z>.54f&&hi[t].z<.73f&&std::max(lo[t].x,-hi[t].x)>.08f, screen=hi[t].y>1.12f&&lo[t].z>.48f; if(!mirrors&&!screen) keep.insert(keep.end(),{g.i[i],g.i[i+1],g.i[i+2]}); }
    g.i.swap(keep); m=upload(dev,g); m.base=whole.base; m.nor=whole.nor; m.arm=whole.arm; return m; }
// Where this bike's rider takes hold in the first-person view: his own grip, brought up and forward where it would be below the picture (metres, bike space; the left one)
inline float3 gripOf(const Page&P,int bike){ const Seat&seat=bikeList()[bike].seat; const float3 g=v3(-seat.grip.x,seat.grip.y,seat.grip.z)*.01f-P.eye; const float d=std::max(dot(g,P.f),.43f), k=1/(dot(g,P.f)*P.t);
    return P.at(1000-std::clamp(-dot(g,P.r)*k,385.f,445.f),std::min(562.5f-dot(g,P.u)*k,975.f),d); }
// His hands are solved once on the grips: the made gloves are bound to his hand bones there, so wherever the bones go the gloves go
inline void gloves(Cockpit&c,id<MTLDevice> dev,const BikeModel&B,const Geo&sleeve,int bike,const Page&P,Geo&bar,float3*perch){          // perch: gets the place of a mirror's clamp beside each grip
    const float3 left=gripOf(P,bike); c.grip[0]=v3(-left.x,left.y,left.z)*100; c.grip[1]=v3(-c.grip[0].x,c.grip[0].y,c.grip[0].z); c.pivot=v3(-B.pivot.x,B.pivot.y,B.pivot.z)*100; c.axis=v3(B.axis.x,-B.axis.y,-B.axis.z);
    std::vector<float4x4> M(RIG->s.name.size()); RiderPose p; Body b; b.bike=bike; b.speed=34; b.throttle=.8f; p.tuck=tuckOf(b); p.onBar=true; p.bar[0]=c.grip[0]; p.bar[1]=c.grip[1]; RIG->solve(p,bikeList()[bike].seat,M.data());
    Geo hands;
    for(int i=0;i<2;i++){ const float s=i?1.f:-1.f; const int H=RIG->hand[i]; const float3 wrist=RIG->s.bind[H]; const float4 w=simd_mul(M[H],simd_make_float4(wrist.x,wrist.y,wrist.z,1));          // where his wrist really came to, in case an arm was too short
        const float3 o=v3(-w.x,w.y,w.z)*.01f-v3(s*.010f,.034f,-.060f); const Hold h=holdOf(o,s); const size_t v0=hands.v.size(), i0=hands.i.size(); hand(hands); place(hands,v0,i0,h);
        const float4x4 back=simd_inverse(M[H]); for(size_t k=v0;k<hands.v.size();k++){ Vtx&v=hands.v[k]; const float4 q=simd_mul(back,simd_make_float4(-v.p.x*100,v.p.y*100,v.p.z*100,1)), n=simd_mul(back,simd_make_float4(-v.n.x,v.n.y,v.n.z,0)); v.p={q.x,q.y,q.z}; v.n={n.x,n.y,n.z}; v.jn={uint8_t(H),0,0,0}; v.wt={255,0,0,0}; }
        for(size_t k=i0;k+2<hands.i.size();k+=3) std::swap(hands.i[k+1],hands.i[k+2]);          // the rider's space is a mirror of the bike's
        gauntlet(hands,sleeve,RIG->fore[i],H,-s);          // the model's left arm lies on the left of its own space
        handlebar(bar,h,B.pivot); perch[i]=h.at(v3(-.118f,.022f,.002f)); }
    c.hands=upload(dev,hands); }
// (the names are those of bikes.mm, in the order of models.bike)
// The steering's own bars, grips, switches and mirrors go too: ours are drawn instead
inline Mesh withoutBars(id<MTLDevice> dev,const std::string&root,const BikeModel&B,int bike){
    Mesh m; Geo g; static const char*const ID[7]={"naked","sport","cruiser","scrambler","nineteen","supermoto","bagger"}; if(bike>6||!readGeo(cacheOf(root)+"/bike-"+ID[bike]+"-1-0-b.geo",g)) return m; std::vector<uint32_t> keep;
    for(size_t i=0;i<g.i.size();i+=3){ float3 c=v3(0,0,0); for(int k=0;k<3;k++){ const auto&p=g.v[g.i[i+k]].p; c+=v3(p.x,p.y,p.z)/3; } const bool own=bike==6?c.z<.205f&&c.y>.86f&&fabsf(c.x)>.05f:fabsf(c.x)>.145f&&c.y>B.pivot.y-.10f; if(!own) keep.insert(keep.end(),{g.i[i],g.i[i+1],g.i[i+2]}); }
    if(bike==6){          // the touring bike's fairing stays, its bars and its dark screen go: the screen is sawn off along a straight line behind the hood of the clocks
        std::vector<uint32_t> in; in.swap(keep); typedef std::vector<uint32_t> Poly;
        auto side=[&](const Poly&q,auto f,bool above){ Poly o; for(size_t k=0;k<q.size();k++){ const uint32_t a=q[k], b=q[(k+1)%q.size()]; const float fa=above?f(g.v[a]):-f(g.v[a]), fb=above?f(g.v[b]):-f(g.v[b]); if(fa>=0) o.push_back(a); if((fa>=0)!=(fb>=0)){ const float t=fa/(fa-fb); Vtx A=g.v[a], M=A; const Vtx&E=g.v[b]; M.p={lerpf(A.p.x,E.p.x,t),lerpf(A.p.y,E.p.y,t),lerpf(A.p.z,E.p.z,t)}; M.n={lerpf(A.n.x,E.n.x,t),lerpf(A.n.y,E.n.y,t),lerpf(A.n.z,E.n.z,t)}; M.uv={lerpf(A.uv.x,E.uv.x,t),lerpf(A.uv.y,E.uv.y,t)}; o.push_back(uint32_t(g.v.size())); g.v.push_back(M); } } return o; };
        auto add=[&](const Poly&q){ for(size_t k=2;k<q.size();k++) keep.insert(keep.end(),{q[0],q[k-1],q[k]}); }; auto ahead=[](const Vtx&v){ return v.p.z-.352f; }; auto high=[](const Vtx&v){ return v.p.y-1.312f; }; auto top=[](const Vtx&v){ return v.p.y-1.366f; };
        std::vector<char> dark; for(Vtx&v:g.v) if(dark.push_back(v.mr.y==26&&v.mr.z==255&&v.mr.w==0),dark.back()){ v.mr={0,107,64,201}; v.col={28,28,29,255}; }          // what is left of its foot is the same black plastic
        for(size_t i=0;i<in.size();i+=3){ const Poly t={in[i],in[i+1],in[i+2]}; if(dark[in[i]]){ add(side(t,high,false)); continue; } add(side(side(t,ahead,false),top,false)); add(side(side(t,ahead,true),high,false)); } }
    g.i.swap(keep); m=upload(dev,g); m.base=B.part[0][1].base; m.nor=B.part[0][1].nor; m.arm=B.part[0][1].arm; return m; }
inline std::vector<Cockpit> build(id<MTLDevice> dev,const Models&M,const std::string&root){          // needs RIG
    std::vector<Cockpit> o; for(size_t i=0;i<M.bike.size();i++){ const Page P{int(i)}; Geo shell,bars,glass; Cockpit c; float3 perch[2];
        controls(P,M.bike[i],bars,i!=6); gloves(c,dev,M.bike[i],M.sleeve,int(i),P,bars,perch);
        // only what the bike really has: mirrors on the handlebar, turning with it (barMirrors), or on the fairing (sports bike, tourer); the supermoto has none.
        // A windscreen and a fairing's edge only for the sports bike: the tourer's own fairing stays in sight (withoutBars), the others have neither.
        c.glassOnBar=barMirrors(int(i)); if(i!=5) for(int side=0;side<2;side++) mirror(P,side,c.glassOnBar?bars:shell,glass,c.glassOnBar?&perch[side]:nullptr);
        if(i==1){ windscreen(P,shell,glass); fairing(P,shell); }
        c.fork=withoutBars(dev,root,M.bike[i],int(i)); c.shell=upload(dev,shell); c.bars=upload(dev,bars); c.glass=upload(dev,glass); if(i==1) c.own=withoutOwn(dev,root,M.bike[i].part[0][0]); o.push_back(c); } return o; }
}
