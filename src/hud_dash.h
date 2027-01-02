// The instruments on the handlebar, as the rider sees them in the first-person view. Each bike wears its own, made the way real ones are:
// a sports LCD with shift lights, a colour TFT, one big chrome clock, a rally LCD, a pair of classic clocks,
// the supermoto's small night-blue computer, and the touring bike's two clocks in the fairing with a screen between them.
// Drawn in the display's own units (x right, y down, from its middle, sizes in dash_shape.h); UI::projectDash then lays it on the 3D housing.
#pragma once
#include "hud_common.h"
#include "dash_shape.h"
namespace dash {
// what the instruments read at this moment
struct Read { int bike=0, gear=1, kmh=0, scale=10; float rpm=0, limit=9000, fill=0, red=.9f, trip=0, odo=0, water=70, fuel=1, night=0, hour=12; bool reverse=false, shift=false, reserve=false, manual=false; const char*name=""; };
inline float4 dim(float4 c,float k){ return simd_make_float4(c.x*k,c.y*k,c.z*k,c.w); }
inline float2 at(float x,float y){ return simd_make_float2(x,y); }
inline void disc(UI&u,float x,float y,float r,float4 c){ u.box(x-r,y-r,2*r,2*r,c,r); }
inline void ring(UI&u,float x,float y,float r,float w,float4 c){ u.box(x-r,y-r,2*r,2*r,c,r,0,w); }
inline void glow(UI&u,float x,float y,float r,float4 c){ u.box(x-r,y-r,2*r,2*r,c,r,r); }
inline std::string num(const char*f,double v){ char s[32]; snprintf(s,sizeof s,f,v); return s; }
inline std::string timeText(float hour){ const float h=fmodf(fmodf(hour,24.f)+24.f,24.f); char s[16]; snprintf(s,sizeof s,"%02d:%02d",int(h),int((h-int(h))*60)); return s; }
// ---------------------------------------------------------------- warning lamps
enum Sign { NEUTRAL, BEAM, LEFT, RIGHT, OIL, FUEL };
inline void lamp(UI&u,float x,float y,float r,Sign s,bool on,float night){
    static const uint32_t C[6]={0x2CF36A,0x2F7BFF,0x35E65A,0x35E65A,0xFF3020,0xFFA81C};
    const float4 c=on?rgb(C[s]):dim(rgb(0x6A7078),.55f-.3f*night);
    disc(u,x,y,r,rgb(0x050608)); ring(u,x,y,r,1.6f,dim(rgb(0x3A3F45),1-.6f*night));
    if(on) glow(u,x,y,r*1.9f,rgb(C[s],.55f));
    const float k=r*.62f, w=std::max(1.6f,r*.17f);
    auto L=[&](std::initializer_list<float> v){ std::vector<float2> p; for(auto i=v.begin();i!=v.end();i+=2) p.push_back(at(x+*i*k,y+*(i+1)*k)); u.line(p,w,c); };
    if(s==NEUTRAL){ L({-.55f,.7f,-.55f,-.7f,.55f,.7f,.55f,-.7f}); }
    else if(s==BEAM){ L({.1f,-.75f,.55f,-.65f,.9f,0,.55f,.65f,.1f,.75f,.1f,-.75f}); for(int i=-1;i<=1;i++) L({-.95f,i*.5f,-.25f,i*.5f}); }
    else if(s==LEFT||s==RIGHT){ const float d=s==LEFT?-1.f:1.f; L({d*.9f,0,d*.1f,-.75f,d*.1f,-.3f,-d*.85f,-.3f,-d*.85f,.3f,d*.1f,.3f,d*.1f,.75f,d*.9f,0}); }
    else if(s==OIL){ L({-1.f,-.25f,-.55f,-.05f,-.15f,-.4f,.4f,-.4f,.95f,-.55f,.4f,.45f,-.55f,.45f,-.55f,-.05f}); L({.95f,.1f,.95f,.4f}); }
    else { L({-.65f,.75f,-.65f,-.75f,.2f,-.75f,.2f,.75f,-.65f,.75f}); L({-.4f,-.35f,-.05f,-.35f}); L({.2f,.0f,.6f,.1f,.6f,.5f,.85f,.4f,.85f,-.4f,.55f,-.7f}); } }
// ---------------------------------------------------------------- liquid crystal figures, with the unlit segments faintly there
inline void figure(UI&u,float x,float y,float w,float h,float t,int mask,float4 on,float4 off,float slant){
    auto P=[&](float a,float b){ return at(x+a+slant*(h-b),y+b); }; const float g=t*.62f, m=h*.5f;
    const float S[7][4]={{g,0,w-g,0},{w,g,w,m-g},{w,m+g,w,h-g},{g,h,w-g,h},{0,m+g,0,h-g},{0,g,0,m-g},{g,m,w-g,m}};
    for(int i=0;i<7;i++){ const bool lit=mask>>i&1; if(!lit&&off.w<=0) continue; u.line({P(S[i][0],S[i][1]),P(S[i][2],S[i][3])},t,lit?on:off); } }
static const int FIGURE[10]={0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F}; static const int FIGURE_R=0x50;
// a whole number, right-aligned at `right`, in `n` places; tenths = a point before the last figure
inline void figures(UI&u,int value,int n,float right,float y,float w,float h,float t,float4 on,float4 off,float slant=.09f,bool tenths=false){
    const float step=w+t*1.9f; int v=std::max(0,value);
    for(int i=0;i<n;i++){ const bool show=i==0||v>0||(tenths&&i==1); const float x=right-w-i*step-(tenths&&i>0?t:0)-slant*h; figure(u,x,y,w,h,t,show?FIGURE[v%10]:0,on,off,slant); v/=10; }
    if(tenths) u.box(right-w-t*1.9f-slant*h*.5f+t*.1f,y+h-t*.5f,t,t,on,t*.3f); }
inline void gearFigure(UI&u,const Read&r,float x,float y,float w,float h,float t,float4 on,float4 off){ figure(u,x,y,w,h,t,r.reverse?FIGURE_R:FIGURE[std::clamp(r.gear,0,9)],on,off,.09f); }
// ---------------------------------------------------------------- a round clock in a chrome ring
struct Clock { float x,y,R; int majors,minors; int step; float value; float red; const char*unit; uint32_t face, marks, backlight; };
inline void clockFace(UI&u,const Clock&c,float night){
    const float lit=1-.72f*night, x=c.x, y=c.y, R=c.R;
    u.box(x-R-6,y-R+2,2*R+12,2*R+14,rgb(0,.55f),R+6,14);                          // its shadow on the bike
    disc(u,x,y,R,dim(rgb(0x8C939B),lit)); ring(u,x,y,R,2.f,dim(rgb(0x2B2F34),lit));
    u.arc(x,y,R-5.5f,-1.35f,1.15f,7,dim(rgb(0xE9EEF2),lit));                          // sky in the chrome above
    u.arc(x,y,R-6.5f,1.75f,4.35f,6,dim(rgb(0x474D55),lit));                          // road in it below
    u.arc(x,y,R-3.5f,2.35f,3.85f,2.4f,dim(rgb(0xC7CDD3),lit));
    u.arc(x,y,R-8.f,-2.1f,-1.5f,3,dim(rgb(0xF6F8FA),lit));
    disc(u,x,y,R-10,rgb(0x030405)); disc(u,x,y,R-13.5f,rgb(c.face));
    if(night>.01f) u.box(x-R*.75f,y-R*.75f,R*1.5f,R*1.5f,rgb(c.backlight,.10f*night),R*.75f,R*.5f);
    const float a0=-2.36f, a1=2.36f; const float4 ink=night>.5f?rgb(c.backlight):rgb(c.marks), soft=simd_make_float4(ink.x,ink.y,ink.z,.6f);
    auto P=[&](float a,float r){ return at(x+sinf(a)*r,y-cosf(a)*r); };
    if(c.red<1) u.arc(x,y,R-19,lerpf(a0,a1,c.red),a1,6,rgb(0xE0251A));
    const int n=c.majors*c.minors;
    for(int i=0;i<=n;i++){ const float f=float(i)/n, a=lerpf(a0,a1,f); const bool major=i%c.minors==0, red=f>=c.red-.001f;
        u.line({P(a,R-(major?27:22)),P(a,R-16)},major?3.4f:1.5f,red?rgb(0xFF4A36):major?ink:soft);
        if(major){ const float2 q=P(a,R-(c.majors>8?40:42)); const std::string s=std::to_string(i/c.minors*c.step); const float size=c.step>=10?R*.155f:R*.19f; u.text(s,q.x,q.y+size*.34f,size,red?rgb(0xFF4A36):ink,BOLD,1); } }
    u.text(c.unit,x,y-R*.25f,R*.135f,soft,SEMI,1,.5f); }
inline void clockNeedle(UI&u,const Clock&c,float night){
    const float a=lerpf(-2.36f,2.36f,std::clamp(c.value,0.f,1.f)), R=c.R; const float2 d=at(sinf(a),-cosf(a)), o=at(c.x,c.y), drop=at(3,5);
    u.line({o-d*(R*.16f)+drop,o+d*(R-19)+drop},5,rgb(0,.45f));
    const float4 red=rgb(0xFF3A1C);
    if(night>.01f) u.line({o,o+d*(R-19)},11,rgb(0xFF3A1C,.22f*night));
    u.line({o-d*(R*.18f),o-d*6},8,rgb(0x17191C));
    u.line({o-d*6,o+d*(R*.46f)},6.2f,red); u.line({o+d*(R*.44f),o+d*(R*.70f)},4.2f,red); u.line({o+d*(R*.68f),o+d*(R-19)},2.4f,red);
    const float lit=1-.7f*night;
    disc(u,c.x,c.y,14,dim(rgb(0x1A1D20),lit)); ring(u,c.x,c.y,14,2.5f,dim(rgb(0xAEB5BC),lit)); disc(u,c.x,c.y,6.5f,dim(rgb(0x4B5158),lit)); disc(u,c.x-2,c.y-2.5f,2.4f,dim(rgb(0xE8EDF1),lit)); }
inline void clockGlass(UI&u,float x,float y,float R,float night){
    const float a=1-.6f*night;
    u.arc(x,y,R*.66f,-1.55f,-.35f,R*.20f,W(.035f*a)); u.arc(x,y,R*.70f,-1.35f,-.55f,R*.07f,W(.04f*a)); u.arc(x,y,R-15,-1.25f,-.25f,2.2f,W(.22f*a)); u.arc(x,y,R-15,2.1f,2.75f,1.6f,W(.10f*a)); }
// an odometer with rolling drums: six figures, the last one black on white
inline void drums(UI&u,float x,float y,float km,float night){
    const float w=13.5f, h=19; long v=long(std::max(0.f,km)*10);
    u.box(x-3*w-3,y-2,6*w+6,h+4,rgb(0x8C939B,1),4); u.box(x-3*w-1,y,6*w+2,h,rgb(0x020203),2);
    for(int i=0;i<6;i++){ const float cx=x+3*w-w*.5f-i*w; if(!i) u.box(cx-w*.5f+1,y+1,w-2,h-2,dim(rgb(0xE8E6DF),1-.5f*night),1); u.text(std::to_string(v%10),cx,y+h-4,16,i?rgb(0xE8E6DF):rgb(0x101010),BOLD,1); v/=10; }
    u.box(x-3*w-1,y,6*w+2,4,rgb(0,.55f)); u.box(x-3*w-1,y+h-4,6*w+2,4,rgb(0,.55f)); }
// ---------------------------------------------------------------- the black case and the glass of a flat screen
inline void plastic(UI&u,float w,float h,float r,float night){
    const float lit=1-.7f*night;
    u.box(-w/2-4,-h/2+2,w+8,h+10,rgb(0,.5f),r+6,12);
    u.box(-w/2,-h/2,w,h,dim(rgb(0x2E3237),lit),r); u.box(-w/2+2,-h/2+3,w-4,h-4,dim(rgb(0x101214),lit),r-2);
    u.line({at(-w/2+r,-h/2+2),at(w/2-r,-h/2+2)},1.6f,dim(rgb(0x8E969F),lit)); }
inline void sheen(UI&u,float x,float y,float w,float h,float night,float much=1){          // light lying across the glass
    const float a=(1-.75f*night)*much;
    u.box(x+w*.06f,y+3,w*.24f,h-6,W(.045f*a),8,10,0,.32f); u.box(x+w*.33f,y+3,w*.06f,h-6,W(.04f*a),4,6,0,.32f);
    u.box(x,y,w,h,W(.10f*a),8,0,1.4f); u.box(x,y,w,6,rgb(0,.22f),3); }
inline void screw(UI&u,float x,float y,float night){ const float lit=1-.7f*night; disc(u,x,y,6,dim(rgb(0x9AA1A9),lit)); disc(u,x,y,3.4f,dim(rgb(0x3A3F45),lit)); u.line({at(x-3,y+2),at(x+3,y-2)},1.4f,rgb(0x0A0B0C)); }
// ================================================================ the sports bike: a grey liquid crystal screen under a row of shift lights
inline void sportLcd(UI&u,const Read&r){
    const float n=r.night; plastic(u,480,206,44,n);
    for(int i=0;i<10;i++){ const float x=-108+24*i, y=-85; const uint32_t c=i<4?0x2CF36A:i<7?0xFFC21A:0xFF2A1A; const bool on=r.shift||r.fill>r.red*(.56f+.044f*i);
        disc(u,x,y,8.5f,rgb(0x050607)); const uint32_t lit=r.shift?0x2CF36A:c; if(on){ glow(u,x,y,17,rgb(lit,.6f)); disc(u,x,y,6.5f,rgb(lit)); disc(u,x-2,y-2,2,W(.8f)); } else { disc(u,x,y,6.5f,dim(rgb(c),.09f)); disc(u,x-2,y-2,1.6f,W(.12f)); } }
    const float X=-180, Y=-71, SW=360, SH=160;
    u.box(X-5,Y-5,SW+10,SH+10,rgb(0x020303),14);
    const float4 paper=n>.5f?rgb(0x9FD4E0):rgb(0xC4CEC3), ink=rgb(0x0F1618), ghost=rgb(0x0F1618,.07f), thin=rgb(0x0F1618,.62f);
    u.box(X,Y,SW,SH,paper,9); u.box(X+2,Y+2,SW-4,SH-4,rgb(0x2A3A34,.10f),9,16,0);
    // the rev counter: strokes that climb and grow, with their figures over them
    const int N=46; const float scale=r.scale*1000.f;
    auto base=[](float f){ return -6.f-34*sinf(f*1.5707963f); };
    for(int i=0;i<N;i++){ const float f=(i+.5f)/N, x=-160+320*f, b=base(f), hh=9+13*f; const bool red=f*scale>=r.limit*r.red, on=f<=r.fill;
        u.line({at(x,b),at(x+hh*.16f,b-hh)},5,on?(red?rgb(0xC5140C):ink):(red?rgb(0xC5140C,.28f):ghost)); }
    const int every=r.scale>12?2:1;
    for(int k=0;k<=r.scale;k+=every){ const float f=float(k)/r.scale, x=-160+320*f, top=base(f)-(9+13*f); u.text(std::to_string(k),x+3,top-4,14.5f,k*1000>=r.limit*r.red?rgb(0xC5140C):ink,BOLD,1); }
    u.text("x1000 tr/min",168,6,12,thin,SEMI,2);
    u.line({at(X+10,11),at(X+SW-10,11)},1.4f,thin);
    // left: trip, total, water, time
    const char*label[4]={"TRIP","ODO","EAU","HEURE"}; const std::string value[4]={num("%.1f km",r.trip),num("%.0f km",r.odo),num("%.0f °C",r.water),timeText(r.hour)};
    for(int i=0;i<4;i++){ const float y=30+17.5f*i; u.text(label[i],X+11,y,14,thin,BOLD,0,.5f); u.text(value[i],-52,y,17,ink,BOLD,2); }
    u.line({at(-44,18),at(-44,82)},1.4f,thin);
    // the gear, big, in the middle
    gearFigure(u,r,-22,22,34,60,8.5f,ink,ghost);
    u.text(r.manual?"MAN":"AUTO",40,80,11.5f,thin,BOLD,1);
    u.line({at(58,18),at(58,82)},1.4f,thin);
    // speed, and the tank under it
    figures(u,r.kmh,3,168,20,25,43,6,ink,ghost);
    u.text("km/h",170,80,14,ink,BOLD,2);
    u.text("E",68,80,13,thin,BOLD,1); for(int i=0;i<6;i++) u.box(76+9*i,70,7,10,i<int(ceilf(r.fuel*6))?(r.reserve?rgb(0xC5140C):ink):ghost,1); u.text("F",136,80,13,thin,BOLD,1);
    sheen(u,X,Y,SW,SH,n);
    lamp(u,-210,-26,12,NEUTRAL,false,n); lamp(u,-210,8,12,LEFT,false,n); lamp(u,-210,42,12,BEAM,n>.5f,n);
    lamp(u,210,-26,12,OIL,false,n); lamp(u,210,8,12,RIGHT,false,n); lamp(u,210,42,12,FUEL,r.reserve,n);
    u.text(r.name,0,100,11.5f,dim(rgb(0xA8B0B8),1-.6f*n),BOLD,1,2);
    screw(u,-214,76,n); screw(u,214,76,n); }
// ================================================================ the street bike: a dark colour TFT
inline void streetTft(UI&u,const Read&r){
    const float n=r.night; plastic(u,470,200,30,n);
    const float X=-214, Y=-72, SW=428, SH=162;
    u.box(X-4,Y-4,SW+8,SH+8,rgb(0x010203),12); u.box(X,Y,SW,SH,rgb(0x070C13),8); u.box(X+30,Y+36,SW-60,SH-50,rgb(0x11283C,.45f),40,50);
    const float4 white=rgb(0xF2F6FA), grey=rgb(0x8796A6), accent=rgb(0x2FD6F5);
    // the rev counter across the top
    const int N=55; const float scale=r.scale*1000.f;
    for(int i=0;i<N;i++){ const float f=(i+.5f)/N, x=-196+392*f, hh=13+11*sstep(.05f,.75f,f); const bool red=f*scale>=r.limit*r.red, on=f<=r.fill;
        u.box(x-2.6f,-38-hh,5.2f,hh,on?(red?rgb(0xFF2A1A):r.shift?rgb(0x2CF36A):white):(red?rgb(0x5A1512):rgb(0x1B2531)),1); }
    if(r.fill>.01f) u.line({at(-196,-36),at(-196+392*r.fill,-36)},2.6f,accent);
    const int every=r.scale>12?2:1;
    for(int k=0;k<=r.scale;k+=every){ const float x=-196+392.f*k/r.scale; u.text(std::to_string(k),x,-21,14,k*1000>=r.limit*r.red?rgb(0xFF4A36):grey,BOLD,1); }
    // speed in the middle, the gear to its right
    u.text(std::to_string(r.kmh),28,52,88,white,BLACK,1,-1); u.text("km/h",28,68,15,grey,SEMI,1,1);
    u.box(124,-13,68,78,rgb(0x0E1924),9); u.box(124,-13,68,78,accent,9,0,1.8f);
    u.text(r.reverse?"R":std::to_string(r.gear),158,45,66,white,BLACK,1); u.text(r.manual?"MANUEL":"AUTO",158,59,11.5f,grey,BOLD,1,1);
    u.text(timeText(r.hour),X+16,6,25,white,SEMI); u.text("TRIP",X+16,30,12.5f,grey,BOLD,0,1); u.text(num("%.1f",r.trip),X+106,31,18,white,SEMI,2);
    u.text("EAU",X+16,52,12.5f,grey,BOLD,0,1); u.text(num("%.0f°",r.water),X+106,53,18,white,SEMI,2);
    u.line({at(X+14,71),at(X+SW-14,71)},1.2f,rgb(0x22344A));
    lamp(u,X+24,81,8.5f,FUEL,r.reserve,.4f); for(int i=0;i<8;i++) u.box(X+40+11*i,77,9,8,i<int(ceilf(r.fuel*8))?(r.reserve?rgb(0xFFA81C):accent):rgb(0x1B2531),1);
    u.text(num("ODO  %.0f km",r.odo),X+SW-14,86,15,grey,SEMI,2,.5f);
    sheen(u,X,Y,SW,SH,n,.45f);
    lamp(u,-200,-86,10,LEFT,false,n); lamp(u,-170,-86,10,NEUTRAL,false,n); lamp(u,170,-86,10,BEAM,n>.5f,n); lamp(u,200,-86,10,RIGHT,false,n);
    u.text(r.name,0,-80,13,dim(rgb(0xC3CBD3),1-.6f*n),BOLD,1,3); }
// ================================================================ the scrambler: a rally instrument, amber crystal in a metal case
inline void rallyLcd(UI&u,const Read&r){
    const float n=r.night, lit=1-.7f*n;
    u.box(-214,-101,428,214,rgb(0,.5f),40,12);
    u.box(-210,-103,420,206,dim(rgb(0x6F757C),lit),34); u.box(-210,-103,420,206,dim(rgb(0xC3C9CF),lit),34,0,2.2f); u.box(-203,-96,406,192,dim(rgb(0x15171A),lit),28);
    const float X=-178, Y=-80, SW=356, SH=142;
    u.box(X-5,Y-5,SW+10,SH+10,rgb(0x020202),12);
    const float4 paper=n>.5f?rgb(0xF08A24):rgb(0xD9A44E), ink=rgb(0x1C1206), ghost=rgb(0x1C1206,.08f), thin=rgb(0x1C1206,.65f);
    u.box(X,Y,SW,SH,paper,8); u.box(X+2,Y+2,SW-4,SH-4,rgb(0x4A2800,.12f),8,16,0);
    const int N=32; const float scale=r.scale*1000.f;
    for(int i=0;i<N;i++){ const float f=(i+.5f)/N, x=-164+328*f; const bool red=f*scale>=r.limit*r.red; u.box(x-3.6f,-71,7.2f,red?24:18,f<=r.fill?ink:rgb(0x1C1206,red?.22f:.09f),.5f); }
    for(int k=0;k<=r.scale;k+=(r.scale>10?2:1)){ const float x=-164+328.f*k/r.scale; u.text(std::to_string(k),x,-33,14,ink,BOLD,1); }
    u.line({at(X+10,-26),at(X+SW-10,-26)},1.6f,thin);
    figures(u,r.kmh,3,36,-20,32,58,8,ink,ghost);
    u.text("km/h",44,58,13,ink,BOLD,2);
    u.line({at(54,-20),at(54,56)},1.6f,thin);
    u.text("TRIP",66,-8,13,thin,BOLD,0,1); figures(u,int(r.trip*10),4,168,-3,13,22,3.4f,ink,ghost,.09f,true);
    u.line({at(62,26),at(X+SW-10,26)},1.4f,thin);
    u.text("RAPPORT",66,48,12,thin,BOLD,0,.5f); gearFigure(u,r,136,31,16,27,4.4f,ink,ghost);
    u.text(timeText(r.hour),X+10,56,16,ink,BOLD); u.text(num("%.0f °C",r.water),X+10,-6,14,thin,BOLD);
    for(int i=0;i<5;i++) u.box(X+10+8*i,6,6,9,i<int(ceilf(r.fuel*5))?ink:ghost,1); u.text("ESS",X+10,29,11,thin,BOLD);
    sheen(u,X,Y,SW,SH,n);
    lamp(u,-90,80,10.5f,LEFT,false,n); lamp(u,-45,80,10.5f,NEUTRAL,false,n); lamp(u,0,80,10.5f,BEAM,n>.5f,n); lamp(u,45,80,10.5f,r.reserve?FUEL:OIL,r.reserve,n); lamp(u,90,80,10.5f,RIGHT,false,n);
    for(float x:{-190.f,190.f}) for(float y:{-84.f,84.f}) screw(u,x,y,n); }
// ================================================================ the cruiser: one big chrome speedometer, with the gear and the revs in a little window
inline void cruiserClock(UI&u,const Read&r){
    const float n=r.night;
    const Clock c={0,0,124,11,2,20,r.kmh/220.f,2,"km/h",0x0C0D10,0xF1EDE2,0xFFC27A};
    clockFace(u,c,n);
    u.box(-50,21,100,37,rgb(0x8C939B),5); u.box(-48,23,96,33,n>.5f?rgb(0xE59340):rgb(0x2A1C0C),3);
    const float4 ink=n>.5f?rgb(0x1A0D02):rgb(0xFF9E2C), ghost=simd_make_float4(ink.x,ink.y,ink.z,.08f);
    gearFigure(u,r,-42,28,12,23,3.6f,ink,ghost); u.line({at(-22,28),at(-22,51)},1.2f,simd_make_float4(ink.x,ink.y,ink.z,.5f));
    figures(u,int(roundf(r.rpm/50))*50,4,35,30,8.6f,19,2.8f,ink,ghost); u.text("tr",37,49,11,ink,BOLD);
    drums(u,0,64,r.odo,n);
    lamp(u,-44,96,9,NEUTRAL,false,n); lamp(u,-15,96,9,LEFT,false,n); lamp(u,15,96,9,BEAM,n>.5f,n); lamp(u,44,96,9,FUEL,r.reserve,n);
    clockNeedle(u,c,n); clockGlass(u,0,0,124,n); }
// ================================================================ the single: two classic clocks side by side, speed and revs
inline void twinClocks(UI&u,const Read&r){
    const float n=r.night, lit=1-.7f*n;
    u.box(-48,58,96,48,dim(rgb(0x17191C),lit),12); u.box(-48,58,96,48,dim(rgb(0x767D85),lit),12,0,1.8f);          // the bridge between them, with its lamps
    const Clock s={-110,0,106,10,2,20,r.kmh/200.f,2,"km/h",0x0A0B0D,0xEDF0EA,0xA9F5D4};
    const Clock t={110,0,106,10,2,1,r.rpm/10000.f,std::min(1.f,r.limit*r.red/10000.f),"x1000 tr/min",0x0A0B0D,0xEDF0EA,0xA9F5D4};
    clockFace(u,s,n); clockFace(u,t,n);
    drums(u,-110,38,r.odo,n); u.text(num("TRIP %.1f",r.trip),-110,76,12.5f,rgb(0xB9C0C4),SEMI,1);
    const float4 paper=n>.5f?rgb(0x8FE8C2):rgb(0xB9C8B4), ink=rgb(0x0E1712);
    u.box(83,27,54,49,rgb(0x8C939B),7); u.box(85,29,50,45,paper,5);
    gearFigure(u,r,101,34,15,26,4.4f,ink,rgb(0x0E1712,.08f)); u.text(r.manual?"MAN":"AUTO",110,71,9.5f,ink,BOLD,1);
    clockNeedle(u,s,n); clockNeedle(u,t,n); clockGlass(u,-110,0,106,n); clockGlass(u,110,0,106,n);
    lamp(u,-25,91,8.5f,NEUTRAL,false,n); lamp(u,0,75,8.5f,r.reserve?FUEL:OIL,r.reserve,n); lamp(u,25,91,8.5f,BEAM,n>.5f,n); lamp(u,0,97,7,LEFT,false,n); }
// ================================================================ the supermoto: a small squat computer, white figures on a night-blue screen,
// the revs in a half circle over the speed, and a shift light standing out at each top corner
inline void motardComputer(UI&u,const Read&r){
    const float n=r.night, lit=1-.7f*n;
    const bool flash=r.shift||r.fill>r.red*.93f;
    plastic(u,280,224,58,n);
    for(float s:{-1.f,1.f}){ const float x=s*140, y=-102; disc(u,x,y,27,dim(rgb(0x2E3237),lit)); disc(u,x,y,24,dim(rgb(0x101214),lit)); disc(u,x,y,15,rgb(0x050607));
        if(flash){ glow(u,x,y,34,rgb(0xB45CFF,.65f)); disc(u,x,y,11,rgb(0xC77DFF)); disc(u,x-3,y-4,3.5f,W(.85f)); } else { disc(u,x,y,11,rgb(0x2A1640)); disc(u,x-3,y-4,2.6f,W(.16f)); } }
    const float X=-122, Y=-90, SW=244, SH=170;
    u.box(X-5,Y-5,SW+10,SH+10,rgb(0x010103),24); u.box(X,Y,SW,SH,rgb(0x0C0B33),20); u.box(X+20,Y+18,SW-40,SH-40,rgb(0x2A2380,.40f),50,60);
    const float4 white=rgb(0xE6F0FF), violet=rgb(0xB45CFF), soft=rgb(0x9C9BE0), ghost=rgb(0xB9C4FF,.07f);
    const int N=27; const float scale=r.scale*1000.f, cy=14;
    auto P=[&](float a,float rad){ return at(sinf(a)*rad,cy-cosf(a)*rad); };
    for(int i=0;i<N;i++){ const float f=(i+.5f)/N, a=lerpf(-1.95f,1.95f,f); const bool red=f*scale>=r.limit*r.red, on=f<=r.fill;
        u.line({P(a,80),P(a,95+5*f)},7.5f,on?(red?rgb(0xFF3D6E):violet):(red?rgb(0x6A1B45):ghost)); }
    const int every=r.scale>8?2:1;
    for(int k=0;k<=r.scale;k+=every){ const float2 q=P(lerpf(-1.95f,1.95f,float(k)/r.scale),69); u.text(std::to_string(k),q.x,q.y+5,13.5f,k*1000>=r.limit*r.red?rgb(0xFF3D6E):soft,BOLD,1); }
    figures(u,r.kmh,3,57,-21,28,53,8,white,ghost);
    u.text("km/h",0,49,13,soft,BOLD,1,1);
    u.line({at(X+16,55),at(X+SW-16,55)},1.4f,rgb(0x9C9BE0,.4f));
    u.box(-19,57,38,22,violet,5); u.text(r.reverse?"R":std::to_string(r.gear),0,75,22,rgb(0x0C0B33),BLACK,1);
    u.text(num("%.0f °C",r.water),-62,74,16,white,SEMI,1); u.text(timeText(r.hour),62,74,16,white,SEMI,1);
    sheen(u,X,Y,SW,SH,n,.5f);
    lamp(u,-69,96,9.5f,NEUTRAL,false,n); lamp(u,-23,96,9.5f,LEFT,false,n); lamp(u,23,96,9.5f,RIGHT,false,n); lamp(u,69,96,9.5f,r.reserve?FUEL:BEAM,r.reserve||n>.5f,n);
    u.text(r.name,0,-99,11.5f,dim(rgb(0xB9A6FF),1-.5f*n),BOLD,1,2.5f); }
// ----------------------------------------------------------------
// ================================================================ the touring bike: speed and revs in two deep black clocks with white figures, and between them a colour screen
inline void tourer(UI&u,const Read&r){
    const float n=r.night, lit=1-.7f*n;
    const Clock s={-150,0,90,11,2,20,r.kmh/220.f,2,"km/h",0x050608,0xF4F6F8,0xA8D4FF};
    const Clock t={150,0,90,6,4,1,r.rpm/6000.f,std::min(1.f,r.limit*r.red/6000.f),"x1000 tr/min",0x050608,0xF4F6F8,0xA8D4FF};
    u.box(-62,-84,124,172,rgb(0,.5f),18,8);
    u.box(-60,-86,120,170,dim(rgb(0x8C939B),lit),16); u.box(-58,-84,116,166,dim(rgb(0x15171A),lit),15);
    const float X=-51, Y=-77, SW=102, SH=152; const float4 white=rgb(0xF2F6FA), grey=rgb(0x8C98A4), orange=rgb(0xFF7A1A);
    u.box(X,Y,SW,SH,rgb(0x06080B),9); u.box(X+10,Y+14,SW-20,54,rgb(0x3A1C08,.55f),24,30);
    u.text(std::to_string(r.kmh),0,-32,46,white,BLACK,1,-1); u.text("km/h",0,-18,12,grey,SEMI,1,.5f);
    u.line({at(X+10,-9),at(X+SW-10,-9)},1.4f,orange);
    u.text(r.reverse?"R":std::to_string(r.gear),-25,31,40,orange,BLACK,1); u.text(r.manual?"MAN":"AUTO",-25,43,10,grey,BOLD,1);
    u.text(timeText(r.hour),45,10,16,white,SEMI,2); u.text(num("%.0f°",r.water),45,27,14,grey,SEMI,2); u.text(num("%.1f",r.trip),45,43,14,grey,SEMI,2);
    for(int i=0;i<8;i++) u.box(X+11+10*i,55,8,11,i<int(ceilf(r.fuel*8))?(r.reserve?rgb(0xFF3020):orange):rgb(0x1C2026),1.5f);
    sheen(u,X,Y,SW,SH,n,.4f);
    clockFace(u,s,n); clockFace(u,t,n);
    drums(u,-150,34,r.odo,n); lamp(u,-172,72,7.5f,LEFT,false,n); lamp(u,-128,72,7.5f,BEAM,n>.5f,n); lamp(u,128,58,7.5f,NEUTRAL,false,n); lamp(u,150,64,7.5f,r.reserve?FUEL:OIL,r.reserve,n); lamp(u,172,58,7.5f,RIGHT,false,n);
    clockNeedle(u,s,n); clockNeedle(u,t,n); clockGlass(u,-150,0,90,n); clockGlass(u,150,0,90,n); }
inline void draw(UI&u,const Race&race,float hour){
    const Body&b=race.b[0]; const auto&spec=bikeList()[size_t(b.bike)];
    static const float BEFORE[7]={12480,3906,28114,9542,17230,2471,41870};          // what each bike had already covered
    Read r; r.bike=b.bike; r.gear=b.gear; r.reverse=b.speed<-.05f; r.kmh=int(roundf(fabsf(b.speed)*3.6f)); r.name=spec.name.c_str();
    r.rpm=bikeRpm(b.bike,b.rpm); r.limit=float(bikeRedline(b.bike)); r.scale=int(ceilf(r.limit/1000.f)); r.fill=std::min(1.f,r.rpm/(1000.f*r.scale)); r.red=.94f;
    r.shift=race.mode==MODE_DRAG&&b.rpm>=.80f&&b.rpm<=.965f&&b.gear<6;
    r.trip=std::max(0.f,b.prog)*.001f; r.odo=BEFORE[b.bike>=0&&b.bike<7?b.bike:0]+r.trip;
    r.water=64+std::min(20.f,std::max(0.f,race.clock)*.25f)+std::clamp(b.rpm,0.f,1.f)*5;
    r.fuel=race.fuelEnabled?std::clamp(race.fuel,0.f,1.f):.86f; r.reserve=race.fuelEnabled&&race.lowFuel; r.manual=race.usesManualGears();
    r.hour=hour; const float h=fmodf(fmodf(hour,24.f)+24.f,24.f); r.night=1-smooth01((h-6.5f)/1.2f)*smooth01((19.6f-h)/1.4f);
    switch(b.bike){ case 1: sportLcd(u,r); break; case 2: cruiserClock(u,r); break; case 3: rallyLcd(u,r); break; case 4: twinClocks(u,r); break; case 5: motardComputer(u,r); break; case 6: tourer(u,r); break; default: streetTft(u,r); }
}
}
