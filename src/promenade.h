#pragma once
#include "math.h"

// Somebody in the street: walking, standing about or sitting at a table.
// A walker's circuit is a capsule 18 m long. Distances, rather than a timer per pedestrian, drive both position and gait.
struct Stroll {
    float3 center, axis, shirt;
    float speed, offset;
    static constexpr int walk=24, poses=walk+2, styles=16;          // in people.bin: moments of a walk, then standing, then sitting; so many persons
    int style=0;
    int pose=0;              // 0 walking, 1 standing, 2 sitting
    float stride=1.3f;       // metres of one stride of this person, so that the feet do not slide
    static constexpr float straight=18, radius=.62f, turn=3.14159265f*radius;
    static constexpr float half=straight+turn, lap=2*half;
    struct Pose { float4x4 model; int frame; bool seated; };

    // nobody lets a motorcycle run them over: they step out of its way
    static void dodge(Pose& p, float3 bike) {
        if(p.seated) return;
        float dx=p.model.columns[3].x-bike.x, dz=p.model.columns[3].z-bike.z, d=sqrtf(dx*dx+dz*dz);
        if(d>=2.8f || fabsf(p.model.columns[3].y-bike.y)>2) return;
        if(d<.01f){ dx=1; dz=0; d=1; p.model.columns[3].x+=1.6f; return; }
        float k=1.6f*(1-d/2.8f)/d; p.model.columns[3].x+=dx*k; p.model.columns[3].z+=dz*k;
    }

    // frame = which mesh: style*poses + the moment
    Pose sample(float seconds) const {
        float3 up=v3(0,1,0), f=axis, pos=center; int moment=walk+pose-1;
        if(pose==0){
            const float gone=seconds*speed+offset;
            float d=fmodf(gone,lap);
            if(d<0) d+=lap;
            f=d<half?axis:-axis;
            const float3 right=cross(up,f);
            const float s=d<half?d:d-half;
            if(s<straight){
                pos=center+f*(s-straight*.5f)-right*radius;
            }else{
                const float a=(s-straight)/radius;
                pos=center+f*(straight*.5f+radius*sinf(a))-right*(radius*cosf(a));
                f=f*cosf(a)+right*sinf(a);
            }
            const float step=gone/stride;
            moment=std::min(walk-1,int((step-floorf(step))*walk));
        }
        auto model=simd_matrix(make_float4(cross(up,f),0),make_float4(up,0),
                               make_float4(f,0),make_float4(pos,1));
        return {model,style*poses+moment,pose==2};
    }
};
