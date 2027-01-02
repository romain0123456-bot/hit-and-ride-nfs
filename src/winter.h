// The first mission takes place on the evening of 1 January: the sun shown is the one really over Nice at that hour,
// setting at 17:04 towards 237 degrees, which seen from the Colline du Château is in the sea, at the far end of the Promenade.
#pragma once
#include "shared.h"
#include "math.h"

namespace winter {
inline bool& on(){ static bool v=false; return v; }
constexpr float START=16.40f, ARRIVE=16.88f, DARK=17.75f;   // the clock of the mission: set off, reach the top, the town is lit
// where the sun stands over 43.695 N, 7.275 E on 1 January at this hour of the clock (CET); x = east, y = up, z = north
inline float3 sun(float hour){
    constexpr float LAT=43.695f*float(M_PI)/180, DEC=-23.01f*float(M_PI)/180;
    const float h=(hour-.57f-12.f)*15.f*float(M_PI)/180;      // noon by the sun is at 12:34 by the clock
    const float x=-cosf(DEC)*sinf(h), y=sinf(LAT)*sinf(DEC)+cosf(LAT)*cosf(DEC)*cosf(h), z=cosf(LAT)*sinf(DEC)-sinf(LAT)*cosf(DEC)*cosf(h);
    return v3(x,std::max(y,-.05f),z);
}
// the colours of the game's day are those of long days; this is the hour of theirs which looks like this hour of a winter day
inline float light(float hour){
    static const float K[][2]={{0,0},{7.0f,4.75f},{8.1f,6.5f},{9.6f,8.5f},{12.57f,13.f},{15.6f,16.75f},{16.9f,19.08f},{17.6f,20.65f},{18.4f,22.25f},{24,24}};
    int i=0; while(i<8&&hour>K[i+1][0]) i++;
    return K[i][1]+(K[i+1][1]-K[i][1])*std::clamp((hour-K[i][0])/(K[i+1][0]-K[i][0]),0.f,1.f);
}
}
