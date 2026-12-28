// Things to collect on the road: boosters, first aid, armour, and something to hit with. They lie somewhere else in every race, and whatever is taken comes back later as something new.
#include "race.h"
const PickupSpec& pickup(int kind){ static const PickupSpec L[P_KINDS]={          // name, how often, colour of its light, what is in the hand afterwards
        {"NITRO",30,v3(.04f,.30f,1.f),0}, {"TURBO",15,v3(1.f,.26f,.015f),0}, {"FIRST AID",15,v3(.05f,1.f,.20f),0}, {"ARMOUR",10,v3(.20f,.75f,1.f),0}, {"BAT",9,v3(1.f,.62f,.06f),BAT}, {"CHAIN",8,v3(1.f,.62f,.06f),CHAIN}, {"CROWBAR",8,v3(1.f,.62f,.06f),CROWBAR}, {"SLEDGEHAMMER",6,v3(1.f,.62f,.06f),HAMMER} }; return L[std::clamp(kind,0,P_KINDS-1)]; }
const char* weaponName(int w){ static const char*const N[WEAPONS]={"FIST","BAT","CHAIN","BATON","CROWBAR","SLEDGEHAMMER"}; return N[std::clamp(w,0,WEAPONS-1)]; }

int Race::anyKind(){ return P_NITRO; }
void Race::strew(){ item.clear(); }          // Underground Moto: no Road Rash floating pickups; NOS refills through Near-Misses, Slipstream & Perfect Shifts
void Race::pickups(){}
