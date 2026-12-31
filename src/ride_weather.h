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

// Smooth dry -> rain -> drying weather progression shared by visibility, visor,
// asphalt reflections and tire grip. Tunnels stay dry via sheltered queries.
struct ProgressiveWeather {
    float rain=0.f;      // 0..1 active precipitation intensity outdoors
    float wetness=0.f;   // 0..1 road wetness (wets quickly, dries slowly)
    float haze=1.f;      // 1..1.55 atmospheric mist/visibility multiplier
    float phase=0.f;     // shower cycle clock in dynamic mode (seconds)

    static float dynamicTarget(float sec){
        const float p=fmodf(std::max(0.f,sec),330.f);
        if(p<160.f) return 0.f;
        if(p<195.f) return .88f*sstep(160.f,195.f,p);
        if(p<270.f) return .88f;
        if(p<295.f) return .88f*(1.f-sstep(270.f,295.f,p));
        return 0.f;
    }

    void advance(float dt,int cycleMode,bool instant=false){
        dt=std::clamp(dt,0.f,.1f);
        if(cycleMode==1) phase+=dt;
        const float targetRain=(cycleMode==2)?.88f:(cycleMode==1?dynamicTarget(phase):0.f);
        if(instant){
            rain=targetRain;
            wetness=std::min(.92f,targetRain*1.05f);
        } else {
            const float rainRate=(targetRain>rain)?.08f:.065f;
            rain+=std::clamp(targetRain-rain,-rainRate*dt,rainRate*dt);
            const float targetWet=std::min(.92f,rain*1.05f);
            const float wetRate=(targetWet>wetness)?(.055f+.03f*rain):.014f;
            wetness+=std::clamp(targetWet-wetness,-wetRate*dt,wetRate*dt);
        }
        haze=1.f+.38f*rain+.17f*wetness;
    }

    float visibleRain(bool sheltered) const { return sheltered?0.f:rain; }
    float surfaceWet(bool sheltered) const { return sheltered?0.f:wetness; }
};
