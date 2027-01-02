// The three heights above the town: Mont Boron with the fort of Mont Alban, Cimiez, and the Observatory on Mont Gros with the Grande Corniche.
// Where their roads turn round is made by tools/nice/build_map.py (FORT and DOME there); what stands there is drawn by nicesummits.h.
// The ways of missions 18 to 20, each up one side and home by the other, are laid by CityGrid::raceLoop through the places below.
#pragma once
#include "shared.h"
#include <string>
#include <vector>

namespace heights {
constexpr float ROUND=12.f;                                             // radius of both rounds
constexpr float FORT_X=2782.f, FORT_Z=212.f, FORT_H=216.f;              // the look-out below the fort of Mont Alban
constexpr float DOME_X=2666.f, DOME_Z=3112.f, DOME_H=371.f;             // before the great dome of the Observatory
constexpr float ABBEY_X=993.f, ABBEY_Z=2423.f;                          // the top of Cimiez, by the monastery

// up = the places gone by on the way to the top, home = those on the way back; the first of up closes the loop
struct Way { const char* id; float2 top; float round; std::vector<float2> up,home; };
inline const std::vector<Way>& ways(){
    auto p=[](float x,float z){ return simd_make_float2(x,z); };
    static const std::vector<Way> W={
        {"alban",p(FORT_X,FORT_Z),6.f,{p(1546,-62),p(2429,-1219),p(2542,-1073),p(2679,-303)},{p(2679,-303),p(2604,437),p(2309,351)}},
        {"cimiez",p(ABBEY_X,ABBEY_Z),0.f,{p(355,-266),p(360,991),p(433,1422),p(514,2142),p(860,2080),p(1008,2320)},{p(745,2378),p(629,2316),p(514,2142),p(433,1422),p(360,991),p(798,507),p(906,165),p(806,-7),p(456,-134)}},
        {"observatoire",p(DOME_X,DOME_Z),6.f,{p(-420,-490),p(2159,1036),p(2580,2144),p(2932,2457),p(2735,2987)},{p(2735,2987),p(2932,2457),p(2580,2144),p(2159,1036),p(1546,-62),p(1215,-650)}},
    };
    return W;
}
inline bool above(float x,float z){ return z>1562.f||(x>2240.f&&x<2960.f&&z>-1300.f&&z<620.f); }          // the quiet streets up there: Cimiez, Mont Gros, Mont Boron and Mont Alban
inline const Way* wayOf(const std::string& route){ for(const auto&w:ways()) if(route==w.id) return &w; return nullptr; }
}
