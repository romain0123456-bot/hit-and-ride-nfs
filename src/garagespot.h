// Where the garages of the real town stand: for every shop the best house wall looking onto the street nearby.
// career.cpp moves the place of the shop in front of that door, garagefront.h builds the front on the wall.
#pragma once
#include "citygrid.h"
#include "nicemap.h"
#include <algorithm>
#include <cmath>
#include <vector>

struct GarageFront {
    float2 door,t,n;            // middle of the door on the wall; t = along the wall, to the right of who looks at it; n = out to the street
    float2 stand,mid; float out;          // where one pulls up on the pavement; the street in front, and how far it is from the wall
    float kerb,base,width,height; int kind; float3 col;
    const char* id;
};
inline std::vector<GarageFront>& garageFronts(){ static std::vector<GarageFront> all; return all; }          // filled when the places of the town are made

inline bool findGarageFront(const CityGrid& G,float2 at,GarageFront& out){
    const NiceMap& M=*G.real; float best=1e9f;
    for(const auto& h:M.houses){
        if(simd_distance(h.c,at)>140) continue;
        for(int i=0;i<h.sides;i++){
            const auto& w=M.sides[size_t(h.side0+i)]; if(!w.street||w.hidden) continue;
            const float len=simd_distance(w.a,w.b); if(len<7.6f) continue;
            const float2 t=(w.b-w.a)/len, n=simd_make_float2(t.y,-t.x); const float width=std::min(len-.3f,12.5f);
            const float s=std::clamp(simd_dot(at-w.a,t),width*.5f+.14f,len-width*.5f-.14f); const float2 c=w.a+t*s;
            const float far=simd_distance(c,at); if(far>90) continue;
            const float base=M.height(c.x,c.y)+.15f, high=h.top-base; if(high<5.2f) continue;
            if(std::fabs(M.height(c.x-t.x*3,c.y-t.y*3)-M.height(c.x+t.x*3,c.y+t.y*3))>.55f) continue;
            float half=0; float2 on=c; const float2 probe=c+n*2.f; G.distToStreet(probe.x,probe.y,&half,nullptr,nullptr,&on);
            const float d=simd_dot(on-c,n), side=std::fabs(simd_dot(on-c,t)); if(d<half+.9f||d>half+11||side>d+2) continue;          // the street runs in front of the door
            bool free=true; for(float k:{1.2f,2.6f,4.f}) for(float q:{-2.f,0.f,2.f}){ const float2 p=c+n*std::min(k,d)+t*q; if(M.inHouse(p.x,p.y)) free=false; }
            if(!free) continue;
            const float score=far-width*2.5f+(d-half)*.6f; if(score>=best) continue;
            best=score; out.door=c; out.t=t; out.n=n; out.width=width; out.height=std::min(high-.1f,6.9f); out.base=base; out.out=d; out.mid=on; out.kerb=d-half;
            out.stand=c+n*std::clamp(d-half-.5f,1.4f,3.2f);
        }
    }
    return best<1e8f;
}
