#pragma once
#include "race.h"

// Camera targets only. The rig smooths their movement once per rendered frame.
inline float chaseHeading(const Body& b,float slip,float ahead){
    // The chassis points into the turn during a slide. Keep sight of the
    // actual exit and let a little of the tail movement remain visible.
    const float lead=b.lean*.12f*sstep(3.f,15.f,b.speed);
    return b.yaw-.80f*slip+lead+.10f*ahead;
}
inline float rideFov(const Body& b,bool helmet){
    const float speed=std::max(0.f,b.speed);
    const float rush=sstep(12.f,58.f,speed);
    const float boost=sstep(0.f,.35f,b.nitro);
    if(helmet) return std::min(99.f,80.f+speed*.12f+2.f*rush+8.f*boost);
    return std::min(94.f,56.f+speed*.30f+4.f*rush+2.f*b.throttle+10.f*boost);
}
// First-person gaze drop 10 m ahead: lifts progressively toward the horizon at high speed.
inline float eyesGazeDrop(float speed){
    return lerpf(1.65f,.90f,sstep(14.f,62.f,std::max(0.f,speed)));
}
