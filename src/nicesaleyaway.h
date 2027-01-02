// The market on the Cours Saleya: the loop of the drift session ("saleya") goes round its stalls, east along the line of the second mission and
// back west along the south side. The stalls (nicemarket in nicecentre.h, walls in nicemap.h) stand on the axis between the two.
#pragma once
#include "nicerossettiway.h"

namespace saleya {
constexpr float WEST=656.f, EAST=838.f, HALF=9.5f;          // the straight part of the market, and half the distance between its two lanes
// where the line of the second mission runs at x, between WEST and EAST
inline float north(float x){
    const auto& r=rossetti::way();
    for(size_t i=1;i<r.size();i++) if(r[i-1].x<=x&&r[i].x>x&&r[i].y<-340&&r[i].y>-395) return r[i-1].y+(r[i].y-r[i-1].y)*(x-r[i-1].x)/(r[i].x-r[i-1].x);
    return -370.f;
}
inline float axis(float x){ return north(x)-HALF; }          // the middle of the market
inline const std::vector<float2>& way(){
    static const std::vector<float2> w=[]{
        std::vector<float2> o;
        auto turn=[&](float x,float from){ const float c=axis(x); for(int k=1;k<12;k++){ const float a=from-k*3.14159265f/12; o.push_back(simd_make_float2(x+cosf(a)*HALF,c+sinf(a)*HALF)); } };
        for(float x=WEST;x<EAST;x+=4) o.push_back(simd_make_float2(x,north(x)));
        o.push_back(simd_make_float2(EAST,north(EAST))); turn(EAST,1.5707963f);
        for(float x=EAST;x>WEST;x-=4) o.push_back(simd_make_float2(x,north(x)-2*HALF));
        o.push_back(simd_make_float2(WEST,north(WEST)-2*HALF)); turn(WEST,-1.5707963f);
        return o;
    }();
    return w;
}
}
