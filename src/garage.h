// The workshop of the shops: what can be chosen there, and how the bike rides in and stands on the lift.
// The room is a photograph (assets/garage/atelier.jpg); these are metres as its camera saw them: the camera
// stands at (0, 1.55, 0) and looks along +z. src/shaders/studio.h lights the bike with the same numbers.
#pragma once
#include <algorithm>
#include <cmath>
#include "career.h"

// one line of a menu
enum GarageItem { G_PAINT, G_FINISH, G_VINYL, G_VINYLCOL, G_NEON, G_NEONSYNC, G_RIMNEON, G_FLAME, G_RIMCOL, G_SWING,
                  G_ENGINE, G_WEIGHT, G_MAP, G_GEAR, G_EXHAUST, G_SUSP, G_BRAKES, G_TIRES, G_TURBO, G_MAG, G_NOS, G_POPS };
struct GarageCat { const char* name; int n; int item[5]; };
inline constexpr int GARAGE_CATS=7;
inline const GarageCat& garageCat(int i){
    static const GarageCat C[GARAGE_CATS]={
        {"PERFORMANCE MOTEUR",     5,{G_ENGINE,G_TURBO,G_WEIGHT,G_MAP,G_GEAR}},
        {"ÉCHAPPEMENTS",           3,{G_EXHAUST,G_POPS,G_FLAME}},
        {"SUSPENSIONS & CHÂSSIS",  3,{G_SUSP,G_BRAKES,G_SWING}},
        {"JANTES & PNEUS",         3,{G_RIMCOL,G_RIMNEON,G_TIRES}},
        {"PEINTURE & VINYLES",     4,{G_PAINT,G_FINISH,G_VINYL,G_VINYLCOL}},
        {"NÉONS & VISUELS",        3,{G_NEON,G_NEONSYNC,G_MAG}},
        {"NITRO / NOS",            2,{G_NOS,G_FLAME}},
    };
    return C[std::clamp(i,0,GARAGE_CATS-1)];
}

// the line of a part that is bought in stages: which one (TunePart), or -1
inline int garagePart(int item){ return item==G_ENGINE?UP_ENGINE:item==G_TURBO?UP_TURBO:item==G_WEIGHT?UP_WEIGHT:item==G_BRAKES?UP_BRAKES:item==G_TIRES?UP_TIRES:item==G_NOS?UP_NOS:item==G_EXHAUST?UP_EXHAUST:-1; }

struct GaragePose { float x,y,z,yaw,grade,lean,steer,speed,travelled; bool riding; };
inline constexpr float GARAGE_ARRIVAL=3.0f, GARAGE_SHORT=.9f;          // seconds to ride in from the street, and to roll up the ramp
inline constexpr float GARAGE_PARK_X=.11f, GARAGE_PARK_Z=6.48f, GARAGE_LIFT=.24f;

// The bike `t` seconds after it set off. From the street: through the roller door, round the cart with the screens,
// up the ramp of the lift. The short way only starts at the foot of the ramp.
inline GaragePose garagePose(float t,bool fromStreet){
    struct P { float x,z; };
    const P a={.817f,.576f}, foot={-1.28f,5.50f}, park={GARAGE_PARK_X,GARAGE_PARK_Z};
    const P p0={-2.75f,13.6f}, c1={.70f,9.5f}, c2={-2.70f,4.55f};
    constexpr int N=32; P path[N+2]; int n=0;
    if(fromStreet) for(int i=0;i<=N;i++){ const float u=float(i)/N,v=1-u; path[n++]={v*v*v*p0.x+3*v*v*u*c1.x+3*v*u*u*c2.x+u*u*u*foot.x, v*v*v*p0.z+3*v*v*u*c1.z+3*v*u*u*c2.z+u*u*u*foot.z}; }
    else path[n++]=foot;
    path[n++]=park;
    float len[N+2]={0}; for(int i=1;i<n;i++) len[i]=len[i-1]+std::hypot(path[i].x-path[i-1].x,path[i].z-path[i-1].z);
    const float L=len[n-1], T=fromStreet?GARAGE_ARRIVAL:GARAGE_SHORT, u=std::clamp(t/T,0.f,1.f), s=L*(1-(1-u)*(1-u)), speed=t<T?2*L*(1-u)/T:0.f;
    auto at=[&](float d,P&q,P&dir){ int i=1; while(i<n-1&&len[i]<d) i++; const float seg=std::max(len[i]-len[i-1],1e-4f), k=(d-len[i-1])/seg; dir={(path[i].x-path[i-1].x)/seg,(path[i].z-path[i-1].z)/seg}; q={path[i-1].x+(path[i].x-path[i-1].x)*k,path[i-1].z+(path[i].z-path[i-1].z)*k}; };
    P q,dir,q2,dir2; at(s,q,dir); at(std::min(L,s+.6f),q2,dir2);
    // the ramp starts at its foot and reaches the height of the deck half a metre further on
    auto height=[&](float d){ return GARAGE_LIFT*std::clamp((d-(L-std::hypot(park.x-foot.x,park.z-foot.z)))/.5f,0.f,1.f); };
    const float yf=height(s+.70f), yr=height(s-.70f);
    GaragePose g; g.x=q.x; g.z=q.z; g.y=(yf+yr)*.5f; g.grade=std::atan2(yf-yr,1.4f); g.yaw=std::atan2(dir.x,dir.z);
    float turn=std::atan2(dir2.x,dir2.z)-g.yaw; turn=std::remainder(turn,6.2831853f);
    g.lean=std::clamp(speed*speed*(turn/.6f)/9.8f,-.34f,.34f); g.steer=0; g.speed=speed; g.travelled=s; g.riding=t<T+.12f;
    if(!g.riding){ g.x=park.x; g.z=park.z; g.y=GARAGE_LIFT; g.grade=0; g.yaw=std::atan2(a.x,a.z); g.lean=-.17f; g.steer=-.6f; g.speed=0; }
    return g;
}
