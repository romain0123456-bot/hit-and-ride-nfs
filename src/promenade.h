#pragma once
#include "math.h"

// One capsule-shaped circuit per 24 m slab, between the pergola columns.
// Distances, rather than a timer per pedestrian, drive both position and gait.
struct Stroll {
    float3 center, axis, shirt;
    float speed, offset;
    static constexpr int frames=24, styles=3;
    int style=0;
    static constexpr float straight=18, radius=.62f, turn=3.14159265f*radius;
    static constexpr float half=straight+turn, lap=2*half, stride=lap/30;
    struct Pose { float4x4 model; int frame; };

    Pose sample(float seconds) const {
        float d=fmodf(seconds*speed+offset,lap);
        if(d<0) d+=lap;
        float3 f=d<half?axis:-axis;
        float3 up=v3(0,1,0), right=cross(up,f);
        float s=d<half?d:d-half;
        float3 pos;
        if(s<straight){
            pos=center+f*(s-straight*.5f)-right*radius;
        }else{
            float a=(s-straight)/radius;
            pos=center+f*(straight*.5f+radius*sinf(a))-right*(radius*cosf(a));
            f=f*cosf(a)+right*sinf(a);
        }
        auto model=simd_matrix(make_float4(cross(up,f),0),make_float4(up,0),
                               make_float4(f,0),make_float4(pos,1));
        return {model,style*frames+int(d/stride*frames)%frames};
    }
};
