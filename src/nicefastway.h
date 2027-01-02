// The loops of missions 13 to 16 which are not laid along ordinary streets: the tramway avenue Jean Médecin ("medecin"), the voie Mathis on its
// viaduct ("mathis") and the forecourt of the station with avenue Thiers ("gare"). No car drives on them.
#pragma once
#include "niceways.h"

// lanes on either side of a line, joined by a half turn at each end
static std::vector<float2> niceThereAndBack(const std::vector<float2>& mid,float half){
    std::vector<float2> line,o;          // a point every 4 m
    for(size_t i=0;i+1<mid.size();i++){ const int n=std::max(1,int(simd_distance(mid[i],mid[i+1])/4.f)); for(int k=0;k<n;k++) line.push_back(mid[i]+(mid[i+1]-mid[i])*(float(k)/n)); }
    line.push_back(mid.back());
    const int N=int(line.size());
    auto side=[&](int i){ const float2 d=simd_normalize(line[std::min(N-1,i+1)]-line[std::max(0,i-1)]); return simd_make_float2(d.y,-d.x); };          // to the right of the way there
    auto turn=[&](int i,float sign){ const float2 s=side(i),f=simd_make_float2(-s.y,s.x); for(int k=1;k<12;k++){ const float a=3.14159265f*k/12; o.push_back(line[size_t(i)]+s*(sign*cosf(a)*half)+f*(sign*sinf(a)*half)); } };
    for(int i=0;i<N;i++) o.push_back(line[size_t(i)]+side(i)*half);
    turn(N-1,1);
    for(int i=N-1;i>=0;i--) o.push_back(line[size_t(i)]-side(i)*half);
    turn(0,-1);
    return o;
}
namespace medecin {
constexpr float HALF=4.5f;          // from the middle of the avenue to each of the two lanes
// the middle of the avenue, from the foot of Place Masséna to avenue Thiers
inline const std::vector<float2>& middle(){
    static const std::vector<float2> m=[]{ std::vector<float2> o; for(const auto& a:NICE_AVENUE) o.push_back(simd_make_float2(a[0],a[1])); return o; }();
    return m;
}
inline const std::vector<float2>& way(){ static const std::vector<float2> w=niceThereAndBack(middle(),HALF); return w; }
}
namespace gare {
constexpr float HALF=6.f;          // avenue Thiers one way, the forecourt back
inline const std::vector<float2>& way(){
    static const std::vector<float2> w=[]{
        const float2 t=simd_normalize(simd_make_float2(.854f,.520f)),n=simd_make_float2(-t.y,t.x),from=simd_make_float2(-357,549)+n*HALF;          // along avenue Thiers, n = towards the station
        return niceThereAndBack({from+t*-2.f,from+t*126.f},-HALF);          // right of the way there is away from n
    }();
    return w;
}
}
namespace mathis {
// eastbound from Magnan over the viaduct, and back along the other carriageway: a race only ever runs the first part
inline const std::vector<float2>& way(){
    static const std::vector<float2> w=[]{
        std::vector<float2> o; const NiceWays* W=niceWays(); if(!W) return o;
        auto road=[&](float x,float z)->const NiceWays::Way*{ for(const auto& r:W->ways) if(hypotf(r.at.front().p.x-x,r.at.front().p.z-z)<60) return &r; return nullptr; };
        const auto *east=road(-2148,-1096),*west=road(1262,940); if(!east||!west) return o;
        auto p=[](const NiceWays::Point& q){ return simd_make_float2(q.p.x,q.p.z); };
        for(const auto& q:east->at) if(q.s>=700&&q.s<=3420) o.push_back(p(q));
        float2 a=o.back(),b=o.front(); size_t i=0,j=0; float ni=1e9f,nj=1e9f;
        for(size_t k=0;k<west->at.size();k++){ const float d=simd_distance(p(west->at[k]),a),e=simd_distance(p(west->at[k]),b); if(d<ni){ ni=d; i=k; } if(e<nj){ nj=e; j=k; } }
        for(size_t k=i+4;k+4<j;k++) o.push_back(p(west->at[k]));
        return o;
    }();
    return w;
}
}
