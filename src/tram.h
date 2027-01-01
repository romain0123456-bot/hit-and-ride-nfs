#pragma once
#include "math.h"
#include <algorithm>

// Short, segregated sections of T1. The tracks and the car use the same
// local basis (+X down the track, +Y up) including the grade.
struct TramRun {
    float3 start, end;
    float phase;
    static constexpr float stop=19, dwell=4, travel=25;
    float3 position(float seconds) const {
        float t=fmodf(seconds+phase,2*(travel+dwell));
        if(t<0) t+=2*(travel+dwell);
        t=std::min(t,2*(travel+dwell)-t);
        float u=std::clamp((t-.5f*dwell)/travel,0.f,1.f);
        float span=length(end-start);
        float d=stop+(span-2*stop)*(u*u*(3-2*u));
        return start+(end-start)*(d/span);
    }
    float4x4 at(float3 p) const {
        float3 x=normalize(end-start), z=normalize(v3(-x.z,0,x.x));
        return simd_matrix(make_float4(x,0),make_float4(cross(z,x),0),
                           make_float4(z,0),make_float4(p,1));
    }
};
inline TramRun niceTram(int line){
    if(line==0) return {v3(128.5f,6.31f,-266),v3(83.4f,7.23f,-110),5};
    return {v3(223,6.27f,-272),v3(386,6.32f,-241),23};
}
