#pragma once
#include "career.h"

// Keep atmospheric work inside the existing dynamic-resolution budget. Fall
// back quickly under pressure, recover slowly to avoid alternating frame costs.
struct RideWeather {
    float detail=1.f, travel=0.f, glass=0.f, wind=0.f;
    float4 advance(float dt,float speed,float rain,bool eyes,float relativeScale,bool cut){
        dt=std::clamp(dt,0.f,.1f);
        const float target=sstep(.70f,.97f,relativeScale);
        detail+=(target-detail)*(1.f-expf(-dt*(target<detail?5.f:.7f)));
        const float rush=sstep(4.f,53.f,speed);
        wind=cut?rush:lerpf(wind,rush,1.f-expf(-dt*5.f));
        // Integrate speed. Multiplying absolute game time by the current
        // speed makes every drop teleport when the rider changes gear.
        travel+=dt*(.24f+1.12f*wind);
        if(!eyes) glass=0.f;
        else glass=lerpf(glass,rain,1.f-expf(-dt*(rain>glass?6.f:1.f+wind*1.6f)));
        return simd_make_float4(detail,travel,wind,std::clamp(glass,0.f,1.f));
    }
};

// Blend visibility, never terrain heights. W retains the track's original
// lighting for non-cycle cameras. XYZ match the three daytime presets.
inline float4 reliefWeights(float hour){
    if(hour<0.f) return simd_make_float4(0,0,0,1);
    const float morning=1.f-sstep(todToHour(TOD_MORNING),todToHour(TOD_DAY),hour);
    const float evening=sstep(todToHour(TOD_DAY),todToHour(TOD_SUNSET),hour);
    return simd_make_float4(morning,1.f-morning-evening,evening,0);
}
