// The jobs a gang hands out at its bar: members only, paid each time they are pulled off, ridden in the town's free roam.
#pragma once
#include "career.h"
#include <vector>

enum { JOB_STOPS, JOB_WHEELIE, JOB_PASSES, JOB_ESCAPE };
struct ContractSpec {
    const char* id; int crew, kind, cash, rep;
    const char* title; const char* brief;
    float goal;                          // metres on the back wheel, or close passes to make
    float seconds;                       // 0 = worked out from the length of the ride
    bool noFall, noHit;                  // one fall, or one knock, and the job is lost
    const char* stops[4];                // places of the town to reach, in order
};
inline const std::vector<ContractSpec>& contractList(){
    static const std::vector<ContractSpec> L={
        {"whisky",  CREW_APEX,     JOB_STOPS,   800,  90, "LIVRAISON DE WHISKY",   "Les caisses jusqu'à la gare, sans chuter.",      0,    0, true, false, {"see_gare"}},
        {"tournee", CREW_APEX,     JOB_STOPS,  1100, 120, "TOURNÉE DES BARS",      "Passe aux trois autres bars de la ville.",       0,    0, false,false, {"pub_redline","pub_phantom","pub_jackals"}},
        {"vip",     CREW_REDLINE,  JOB_STOPS,  1200, 130, "CHAUFFEUR VIP",         "Au Negresco : ni chute, ni choc.",               0,    0, true, true,  {"see_negresco"}},
        {"parade",  CREW_REDLINE,  JOB_STOPS,   900, 100, "PARADE DES MONUMENTS",  "Quatre monuments, dans l'ordre du GPS.",         0,    0, false,false, {"see_rauba","see_albert","see_mamac","see_garibaldi"}},
        {"wheelie", CREW_JACKALS,  JOB_WHEELIE, 700,  80, "SHOW WHEELIE",          "250 m en tout sur la roue arrière.",           250,  180, false,false, {}},
        {"volee",   CREW_JACKALS,  JOB_STOPS,  1500, 160, "MOTO VOLÉE",            "Reprends-la à l'Acropolis et ramène-la au bar.", 0,    0, true, false, {"see_acropolis","pub_jackals"}},
        {"passes",  CREW_PHANTOMS, JOB_PASSES, 1000, 110, "FRÔLEMENTS",            "Huit frôlements de voitures.",                   8,  150, false,false, {}},
        {"cavale",  CREW_PHANTOMS, JOB_ESCAPE, 2000, 200, "CAVALE",                "La police arrive : sème-la.",                    0,  240, false,false, {}},
    };
    return L;
}
// What a gang hands a member as they rise (levels of crewRankLevel): its jacket at RUNNER, its paint at STREET, its bike at CAPTAIN.
constexpr int GIFT_JACKET=1, GIFT_PAINT=2, GIFT_BIKE=4;
constexpr int GANG_PAINT=12;             // the first gang paint in paintList(), then one per gang in CrewId order
struct GangStyle { int bike; float3 suit, trim; };
inline const GangStyle& gangStyle(int crew){
    static const GangStyle S[4]={
        {2, v3(.010f,.075f,.150f), v3(.02f,.68f,.95f)},    // AZURA BAY MC: cruiser
        {0, v3(.150f,.006f,.018f), v3(.86f,.54f,.08f)},    // RIVIERA KINGS: naked
        {3, v3(.240f,.060f,.003f), v3(.03f,.03f,.03f)},    // ASPHALT RATZ: scrambler
        {1, v3(.012f,.130f,.028f), v3(.42f,.06f,.86f)},    // VIPER SYNDICATE: sport
    };
    return S[std::clamp(crew,0,3)];
}
struct ContractRun {
    int id=-1, stop=0, passes0=0;
    float from=0, limit=0, done=0, last=0;       // on the race clock
    bool chased=false;
    bool on() const { return id>=0; }
};
