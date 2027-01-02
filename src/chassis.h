// Where the weight of a bike and its rider sits, and what carries it: wheelbase, centre of gravity, fork and shock. Real measurements,
// so that each bike lifts its front or rear wheel when its own weight says so. Only the player's bike is calculated this finely.
#pragma once
#include "race.h"
struct Chassis {
    float base, back, high, mass;      // wheelbase; centre of gravity (rider seated) ahead of the rear axle and above the road (metres); the bike alone (kg)
    float forkHz, forkUp, forkDown;    // how quickly the front springs answer (1/s), how far they stretch and how far they sink from rest (metres)
    float shockHz, shockUp, shockDown; // the same behind
};
inline const Chassis& chassis(int model){
    static constexpr Chassis C[]={
        {1.44f,.720f,.655f,193, 1.95f,.045f,.080f, 2.10f,.040f,.070f},         // naked
        {1.42f,.735f,.665f,201, 2.20f,.035f,.080f, 2.35f,.030f,.065f},         // superbike
        {1.67f,.730f,.585f,310, 1.75f,.040f,.075f, 1.95f,.030f,.055f},         // cruiser
        {1.45f,.715f,.690f,180, 1.70f,.055f,.095f, 1.85f,.050f,.080f},         // scrambler
        {1.36f,.680f,.665f,158, 1.90f,.045f,.080f, 2.05f,.040f,.070f},         // single
        {1.46f,.680f,.740f,150, 1.55f,.075f,.115f, 1.70f,.060f,.095f},         // supermoto: long legs
        {1.63f,.725f,.590f,372, 1.60f,.040f,.075f, 1.75f,.035f,.060f}          // big tourer
    };
    return C[std::clamp(model,0,6)];
}
// The centre of gravity with the rider where he is now. shift = his weight, -1 over the tail .. 1 over the front wheel.
struct Balance {
    float back, front, high;           // ahead of the rear axle, behind the front axle, above the road
    Balance(const Chassis&c,float shift,float longer=0){
        constexpr float REACH=.68f;    // metres he moves, more than a real rider so that one feels it
        const float share=80.f/(c.mass+80.f), s=std::clamp(shift,-1.f,1.f);
        back=c.back+longer+share*REACH*s; front=c.base+longer-back; high=c.high+share*(s>0?.22f:-.05f)*fabsf(s);
    }
    // Turning about one wheel: dist = along the road from that wheel to the centre of gravity, a = how hard the tyre pushes (m/s2), at = the angle already reached.
    static float torque(float dist,float high,float at,float a){
        const float r2=dist*dist+high*high, r=sqrtf(r2), up=atan2f(high,dist)+at;
        return (a*r*sinf(up)-G*r*cosf(up))/(r2+.26f);
    }
    float lift(float at,float a) const { return torque(back,high,at,a); }          // on the rear wheel, a = drive
    float nose(float at,float a) const { return torque(front,high,at,a); }         // on the front wheel, a = braking
    static float stands(float dist,float high){ return 1.5707963f-atan2f(high,dist); }          // the angle at which it would stand by itself
    // the push of the tyre that just carries the bike at this angle
    static float carries(float dist,float high,float at){ return G/tanf(std::clamp(atan2f(high,dist)+at,.2f,1.55f)); }
};
// One end of the bike on its spring: x = sunk from rest (metres, + = compressed), to = where the load on it would bring it to rest.
inline bool spring(float& x,float& v,float to,float hz,float up,float down,float stiff){
    const float w=6.2831853f*hz*(1+.14f*stiff), z=(v>0?.38f:.52f)*(1+.25f*stiff);
    v+=(w*w*(to-x)-2*z*w*v)*DT; x+=v*DT;
    if(x<-up){ x=-up; v=std::max(v,0.f); }
    if(x>down){ x=down; const bool hard=v>.55f; v=std::min(v,0.f)*.3f; return hard; }          // true: it has hit the stop
    return false;
}
