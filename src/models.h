// The bikes and the rider: loading, wheels that turn, simpler copies for far away.
#pragma once
#include "assets.h"
#include "rider.h"
struct BikeModel { Mesh cluster; float4x4 display; Mesh part[3][4]; float3 fw, rw, pivot, axis; float fr=.31f, rr=.31f; int tex=0; bool holes=false; };          // three levels of detail; body, steering, front wheel, rear wheel; wheel sizes; which pictures it wears (1 colour, 2 bumps, 4 surface); holes = brake discs drawn as a picture with holes
// The bikes that come without mirrors and without a windscreen (the naked, the cruiser, the scrambler, the NINETEEN): each is given two mirrors on its handlebar, seen from outside and from the saddle alike.
// The sports bike and the tourer carry their own on their fairings; the supermoto has none.
inline bool barMirrors(int model){ return model==0||(model>=2&&model<=4); }
struct Cockpit { Mesh own, shell, bars, glass, hands, fork; float3 grip[2], pivot, axis; bool glassOnBar=false; };          // own = the body without mirrors of its own (empty: the usual one), shell = fixed to the bike, bars = turns with the fork (grips, switches, levers), hands = the rider's made gloves, fork = the steering without its own bars (empty: the usual one), grip, pivot, axis = where and how his hands hold and turn (rider's space), glass = both mirrors and the windscreen (shaders/f_cockpit); glassOnBar = the mirrors stand on the handlebar, so their glass turns with the fork
struct Models { std::vector<BikeModel> bike; Mesh suit[3], limbs, arms, helmet[3];          /* limbs = only arms and legs: what he sees of himself; arms = the same without hands, for the made gloves of the cockpit, and sleeve = its points, for their cuffs to close on */ id<MTLTexture> letters; Geo sleeve; std::vector<Mesh> plate, bracket, mirrors;          /* mirrors = those of barMirrors(), for the bike seen from outside */ Rider rig; void names(id<MTLDevice> d,id<MTLCommandQueue> q,const std::string&root);          /* writes names and numbers again */ void load(id<MTLDevice> d,id<MTLCommandQueue> q,const std::string&root); };
Geo simplify(const Geo&g,float keep,bool rough=false);  Geo slim(const Geo&g,float err,bool bold=false);                                // keep = share of the triangles
void outfit(Geo&g,const Rider&r); id<MTLTexture> lettering(id<MTLDevice> d,id<MTLCommandQueue> q,const std::string&root,const std::vector<std::pair<std::string,std::string>>&row);          // boots, gloves, plates, hump; names and numbers
std::vector<BikeModel> loadBikes(id<MTLDevice> d,id<MTLCommandQueue> q,const std::string&root); void streetBike(const std::string&file,Geo*part);
void softBox(Geo&g,float3 c,float3 size,float e,u8x4 col,u8x4 mr,int nu=24,int nv=14);
