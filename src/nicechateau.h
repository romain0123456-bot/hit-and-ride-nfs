// The top of the Colline du Château: the terrace one rides up to, with its balustrade and the view over the Baie des Anges.
// The road and the flat ground are made by tools/nice/build_map.py (TERRACE there); what stands on it is ours, here.
#pragma once
#include "shared.h"

namespace chateau {
constexpr float X=1104.f, Z=-390.f, H=82.f, RIM=18.3f;                  // centre, height and parapet of the terrace
constexpr float GATE=104.f, OPEN=30.f;                                  // compass bearing of the road coming in, and half the gap it needs
inline float2 rim(float bearing,float r=RIM){ const float a=bearing*float(M_PI)/180; return simd_make_float2(X+sinf(a)*r,Z+cosf(a)*r); }
inline bool gate(float bearing){ return fabsf(remainderf(bearing-GATE,360.f))<OPEN; }
inline bool on(float x,float z){ return hypotf(x-X,z-Z)<RIM; }
}
