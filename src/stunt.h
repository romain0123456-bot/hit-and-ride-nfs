// The stunt mission: Place Masséna at night, closed for the show. One rides freely on the square for ninety seconds; every figure
// scores, and chaining different ones multiplies. The score lives in the drift fields of Race (driftChain, driftMul, driftScore).
#pragma once
#include "shared.h"
#include <algorithm>
#include <cmath>

namespace stunt {
constexpr float TIME=90.f;
// the square, from the foot of avenue Jean Médecin down to the Fountain of the Sun: all within HALF metres of the line from A to B
constexpr float AX=303,AZ=-125,BX=352,BZ=-234,HALF=26;
constexpr float START_X=308,START_Z=-136, START_YAW=2.719f;          // at the north end, looking down the square
inline const float2 TOWERS[6]={{327.7f,-122.7f},{344.1f,-159.2f},{363.8f,-202.9f},{284.9f,-141.9f},{301.3f,-178.4f},{321.f,-222.1f}};          // the light towers of the show, just outside the square
inline float outside(float x,float z){ const float ex=BX-AX,ez=BZ-AZ,u=std::clamp(((x-AX)*ex+(z-AZ)*ez)/(ex*ex+ez*ez),0.f,1.f); return hypotf(x-AX-ex*u,z-AZ-ez*u)-HALF; }

enum Figure { NONE=0, WHEELIE, SLOW_WHEELIE, CIRCLE, STOPPIE, BURNOUT, SPIN, SLIDE, FIGURES };
constexpr float PTS[FIGURES]={0,300,450,650,500,250,500,350};          // per second
// A figure pays in full for FRESH seconds, then less and less, down to STALE of it. Doing other figures gives it back.
constexpr float FRESH=4.f, STALE=.15f, RECOVER=.5f;          // RECOVER: seconds forgotten for each second of something else
inline float pays(float tired){ return std::fmax(STALE,1.f-std::fmax(0.f,tired-FRESH)/FRESH); }
inline const char* name(int f){ static const char* const N[FIGURES]={"","WHEELING","WHEELING LENT","WHEELING EN ROND","STOPPIE","BURNOUT","TOUR SUR PLACE","GLISSE"}; return N[f>0&&f<FIGURES?f:0]; }
}
