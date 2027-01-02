#pragma once
#include "race.h"

// Camera targets only. The rig smooths their movement once per rendered frame.
inline float chaseHeading(const Body& b,float slip,float ahead){
    // The chassis points into the turn during a slide. Keep sight of the
    // actual exit and let a little of the tail movement remain visible.
    const float lead=b.lean*.12f*sstep(3.f,15.f,b.speed);
    return b.yaw-.80f*slip+lead+.10f*ahead;
}
// The right stick in the saddle. Seen from behind it goes round the bike (sideways) and raises or lowers the camera (up and down); let go, and once the bike rolls
// the camera comes home. Standing still it stays where it was put. In the rider's own eyes it only turns the head, and the head comes back with the stick.
struct LookAround {
    float yaw=0, lift=0, idle=0, head=0, nod=0;          // yaw, head: radians, positive = to the right; lift, nod: -1..1, positive = the camera high, the eyes up
    void step(float x,float y,float speed,bool helmet,float dt){
        const float turn=1-expf(-dt*9.f); head+=((helmet?x*1.75f:0.f)-head)*turn; nod+=((helmet?y:0.f)-nod)*turn;
        if(helmet){ yaw=lift=idle=0; return; }
        if(x!=0||y!=0){ idle=0; yaw=remainderf(yaw+x*2.8f*dt,6.2831853f); lift=std::clamp(lift-y*1.5f*dt,-1.f,1.f); return; }          // stick up = look up = camera low
        if(std::fabs(speed)<2.f){ idle=0; return; } idle+=dt; if(idle<.9f) return; const float home=exp(-dt*3.5f); yaw*=home; lift*=home; if(std::fabs(yaw)<.002f) yaw=0; if(std::fabs(lift)<.002f) lift=0; }
};
inline float rideFov(const Body& b,bool helmet){
    const float speed=std::max(0.f,b.speed);
    const float rush=sstep(12.f,58.f,speed);
    const float boost=sstep(0.f,.35f,b.nitro);
    if(helmet) return std::min(99.f,80.f+speed*.12f+2.f*rush+8.f*boost);
    return std::min(94.f,56.f+speed*.30f+4.f*rush+2.f*b.throttle+10.f*boost);
}
// First-person gaze drop 10 m ahead: preserves the 3D handlebar cluster framing (2.42 m)
// while gently lifting toward the horizon at high motorway speeds.
inline float eyesGazeDrop(float speed){
    return lerpf(2.42f,2.24f,sstep(22.f,65.f,std::max(0.f,speed)));
}
