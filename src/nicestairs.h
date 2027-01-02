// The stairs between the old town and the Colline du Château (the "ESCALIERS …" ways of nice.map, see tools/nice/build_map.py):
// a flat strip a bike can ride up, the steps beside it, and a handrail between the two. Here is where each part lies; the
// collisions are made in nicegrid.h, the look in nicestairsdraw.h.
#pragma once
#include "shared.h"
#include <cstring>
#include <vector>

namespace stairs {
inline bool are(const char* name){ return std::strncmp(name,"ESCALIERS ",10)==0; }
constexpr float RAIL=.35f;      // metres from the middle of the way to the handrail, towards the steps
constexpr float OPEN=4.f;       // nothing stands near the ends: that is where ways meet
constexpr float LIFT=.09f;      // the strip for bikes lies this far above the ground, over the paving
struct Pt { float2 p, t, n; bool rail; };  // place in the middle of the way, direction of the climb, towards the steps; no rail in a sharp bend, it would bar the way
// points every `step` metres or less from one end to the other, climbing towards the hill, which lies to the east; steps on the left
inline std::vector<Pt> walk(std::vector<float2> line, float step){
    std::vector<Pt> out; if(line.size()<2) return out;
    if(line.back().x<line.front().x) line={line.rbegin(),line.rend()};
    std::vector<float> at={0.f}; for(size_t i=1;i<line.size();i++) at.push_back(at.back()+simd_distance(line[i-1],line[i]));
    const float len=at.back()-2*OPEN; if(len<2.f) return out;
    auto on=[&](float s){ size_t i=1; while(i+1<line.size()&&at[i]<s) i++; return line[i-1]+(line[i]-line[i-1])*((s-at[i-1])/std::max(1e-5f,at[i]-at[i-1])); };
    std::vector<float> bends;
    for(size_t i=1;i+1<line.size();i++) if(simd_dot(simd_normalize(line[i]-line[i-1]),simd_normalize(line[i+1]-line[i]))<.9f) bends.push_back(at[i]);
    const int n=std::max(1,int(ceilf(len/step)));
    for(int i=0;i<=n;i++){ const float s=OPEN+len*i/n; const float2 t=simd_normalize(on(s+.6f)-on(s-.6f)); bool rail=true; for(float b:bends) rail&=fabsf(s-b)>2.f; out.push_back({on(s),t,simd_make_float2(-t.y,t.x),rail}); }
    return out;
}
}
