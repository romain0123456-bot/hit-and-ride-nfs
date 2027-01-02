// The race: physics for every rider, traffic, police, laps, Sprint, Circuit, Drag, Outrun & Free Roam. Pure C++, fixed 120 Hz, no graphics.
#pragma once
#include "track.h"
#include "career.h"
#include "math.h"
#include <algorithm>
#include <cstdio>
#include <memory>
constexpr float DT=1.f/120, G=9.81f, LANE=.56f, AHEAD=1200, BEHIND=420;          // LANE = where the cars drive: this share of the way from the middle to the edge; AHEAD, BEHIND = metres of road round the player on which there is traffic

struct Input { float throttle=0, brake=0, frontBrake=0, rearBrake=0, clutch=0, steer=0, weight=0; bool reset=false, hit=false, kick=false, manual=false, nitro=false, stick=false, shiftUp=false, shiftDown=false; };      // frontBrake/rearBrake = independent brakes; clutch = hold + rev + release for wheelie; weight = the rider's: -1 back over the tail, 1 forward over the tank; shiftUp/shiftDown = manual gears
struct Feel { float up=2.5f, back=8.0f, flip=9.0f, curve=.40f, roll0=15, roll1=10.0f, tight=4.0f; }; extern Feel FEEL;                // how the bars answer to a key: how fast they turn, come back, change sides
struct Pack { float base=.80f, near=.16f, far=.22f, ahead=.07f, first=75, every=110, chase=42, arrest=4.8f; }; extern Pack PACK;    // how fast the others ride, how much they wait for us, how often the police comes

constexpr float SHARP=2.4f;        // our bikes turn this much harder than real ones at the same angle: 30 degrees are enough for the tightest bend
struct Arcade { float turn=1.5f, scrub=4.2f, coast=3.6f, brake=1.35f, rail=18.5f; }; extern Arcade ARC;          // only for a person: crisp street handling without unfair barrier throws
inline float bite(float steer){ return 1+(ARC.turn-1)*sstep(.35f,1,fabsf(steer)); }                 // small corrections stay gentle

struct Seat { float3 grip={32.5f,110.5f,21.5f}, hip={0,93.5f,-33}, peg={23.5f,40.5f,-33}; float fwd=.44f, toe=-.42f; };      // where hands, hips and feet go (centimetres), how far the back leans (radians), how far the toes point down
struct BikeSpec {                // what makes one bike ride differently from another
    std::string id, name, kind, line; int model, engine;
    float pull, power, drag, brake, lean;      // hardest push off the line (m/s2), power per kilo, air drag, brakes (m/s2), grip in bends (the angle a real bike would need, radians)
    float agile, tough, dirt; float3 head, tail; Seat seat; float4 plate={.70f,-.95f,.80f,-.80f};
    float finalDrive=1.f;
    float pop=0, most=0, blown=0;                       // how readily the front wheel comes up when the throttle is snapped open in the low gears (0 = it takes the clutch), the speed it never rides above without nitro (m/s, 0 = only the air stops it), and the extra push of the turbo at full pressure
    float speedScale() const { return cbrtf(power/drag)*finalDrive; }
    float top() const;
};
void seatJoints(const Seat&s,float3*o);      // the fifteen joints of a rider sitting there (metres, in the bike's space)
BikeSpec supermotoRide();                    // how a supermoto rides: nervous, eager front wheel, 200 km/h at most. The bike that uses it brings its own name, model, lamps and seat
const std::vector<BikeSpec>& bikeList(); inline int BIKES(){ return int(bikeList().size())-1; }              // how many you can choose; the last one belongs to the police
int bikeRedline(int idx);
// Body::rpm is crank speed / redline, including at idle. Keep the replay layout.
float bikeRpm(int bike,float ratio);
float idleRatio(int engine);
struct MotorFeel {
    float torque[6]; // relative pull at 0, 20, ... 100% of redline
    float open, close, revUp, revDown; // throttle bodies open and close (1/s); crankshaft without load: part of the scale it climbs in a second, and how fast it dies away (1/s)
    float launch, cruiseShift, fullShift, roll, lift;
    float pullAt(float ratio) const;
};
const MotorFeel& motorFeel(int engine);
float freeRev(int engine,float rpm,float throttle,float dt);
struct Transmission {
    float gear[7]; // fraction of theoretical road speed at redline
    float engineBrake, consumption, shiftTime;
};
const Transmission& transmission(int engine);
BikeSpec tunedBike(int idx, const Tuning& t, int crew=-1);
struct BikeBench {
    float topKmh;     // true aero/gearbox top speed (km/h)
    float sprint0100; // 0 -> 100 km/h geared acceleration (s)
    float roll80;     // 80 km/h in 3rd gear, +1 s roll-on speed gain (km/h)
    float stop100;    // 100 -> 0 km/h dry braking distance (m)
    float cornerR;    // minimum steady cornering radius at 100 km/h (m)
    float agile;      // effective agility index
    float nosBottles; // 1..4 NOS bottles
};
BikeBench benchBike(int idx, const Tuning& t, int crew=-1);
struct Who { std::string name; float skill, anger; int weapon, bike; float3 paint, suit, trim; std::string back, number; int crew=0; };      // the people in the race: 0 is the player, the last one is the police
const std::vector<Who>& riderList(); void setMe(const std::string&name,const std::string&number); inline int COP(){ return int(riderList().size())-1; }
struct Paint { std::string name; float3 paint, suit, trim; }; const std::vector<Paint>& paintList(); int paintOf(int bike);      // paintOf = the colour a bike comes in
struct CarSpec { std::string id; float len, wid, high; int share, where; }; const std::vector<CarSpec>& carList(); int carsOn(const TrackDef&d);             // traffic, and how much of it
enum { RIDING, FALL, LIE, RUN, MOUNT, AWAY };                      // what a rider is doing; AWAY = not here yet (police)
enum { FIST, BAT, CHAIN, BATON, CROWBAR, HAMMER, WEAPONS }; const char* weaponName(int w);                                 // legacy enum kept for replay/renderer compatibility
enum { P_NITRO, P_TURBO, P_AID, P_SHIELD, P_BAT, P_CHAIN, P_CROWBAR, P_HAMMER, P_KINDS };
struct PickupSpec { const char*name; float share; float3 light; int weapon; }; const PickupSpec& pickup(int kind);
struct Item { float s=0,d=0,back=0; int32_t kind=0; };
constexpr int TANKS=4; constexpr float NITRO_T=2.8f, ARMOUR_T=20;  // up to 4 NOS bottles with Stage 3 Turbo/NOS
struct Body {                    // one bike and its rider: plain data, so a ride can be saved and played back
    float x=0,z=0,y=0;           // where the tyres touch the ground
    float yaw=0,lean=0,pitch=0,speed=0,steer=0,wheel=0,throttle=0,brake=0;
    float grade=0,vy=0;          // slope under the wheels, suspension
    float s=0,d=0,prog=0;        // metres round the lap, metres right of the centre line, metres ridden since the start line
    float rpm=0,off=0,stuck=0,shake=0;
    float lapT0=0,last=0,best=0,done=0;                     // race clock when this lap began, last lap, best lap, finishing time (0 = still racing)
    float hp=1,wob=0,shove=0,cool=0,sore=0,safe=0;          // stability & recovery fields
    float actT=0,stateT=0,lat=0;
    float bvx=0,bvz=0,bspin=0,tip=1;                        // the bike sliding along on its own
    float fx=0,fz=0,fyaw=0,frun=0,fph=0;                    // the rider on foot after a crash
    int32_t hint=-1,gear=1,lap=0,bike=0,sect=0,place=1;
    int32_t who=0,state=0,act=0,side=1,weapon=0,falls=0,kos=0,air=0,landed=0;
    float nitro=0,shield=0; int32_t tanks=0;
};
struct Doll { float3 p[15], q[15]; float quiet=0; };
struct Car { float x=0,y=0,z=0,yaw=0,s=0,d=0,v=0,want=0,brake=0,stop=0,wheel=0,grade=0,roll=0,hurt=0; int32_t model=0,tint=0,way=1,hint=-1; };
struct Mind { float lane=0,habit=0,rest=2,mood=0,late=0,gap=0; int grudge=-1; float boostReady=0; };
struct Event { int kind, rider; float power; int by=-1; };
enum { HIT_RAIL=1, RESET, LAP, SPLIT, FINISH, COUNT, GO, SWING, BLOW, GRAB, FELL, HIT_CAR, CLIP, BACK, SIREN, BUSTED, BUMP, HORN, LAND, TAKE, BOOST, NEAR_MISS, PERFECT_SHIFT, BAD_SHIFT, NOS_REFILL, OUTRUN_WIN, OUTRUN_LOSE, BACKFIRE, ESCAPED };

struct GridNav {
    int edge=0, dir=1;
    float pos=0, lane=2.8f, turnLimit=0, laneShift=0, hornCd=0;
    // Outside Car so recordings keep their original binary layout.
    int segment=0;
    bool committed=false;
    uint32_t alongsideTick=0;
    float targetLane=0, signalT=0, stuckT=0;
    int signalDir=0; // -1 = left blinker (passing lane), +1 = right blinker, 0 = off
    float2 curve[4]{}, waypoint{};
};

// The way a biker of the gangs is about to take through the real town: the lane, the bends and the red lights ahead. A ring of points two metres apart.
struct Cruise {
    static constexpr int N=64; static constexpr float STEP=2.f;
    float2 p[N]{}; float lo[N]{}, hi[N]{};  // the point, and how far to step aside there, left (-) and right
    int16_t light[N]{};                     // the signal whose stop line is here, or -1
    int first=0, count=0, edge=0, dir=1;    // edge, dir, pos: where the last point lies
    float pos=0, step=0, wait=0;            // step = how far aside we ride now, wait = how long we have stood in a queue or at a light
    bool fast=false;                        // one of those who take the left lane
};

// Patrols follow the actual streets ridden by the player. A sample every
// four metres avoids a shortest-path search for each bike at 120 Hz.
struct Pursuit {
    static constexpr int capacity=112, units=3, blockers=2;
    // Two extra stationary patrols only in city roam, outside the chase AI.
    float nextBlock=0, blockUntil=0, blockGap=0;
    float blockX=0, blockZ=0, blockYaw=0;
    bool struck=false;
    struct Point { float x=0,z=0,yaw=0; };
    Point trail[capacity]{};
    int written=0, cursor[units]{}, heat=0;
    float offence=0, escape=0, nextUnit=0;
    bool sightLost=false;
    const Point& at(int id) const { return trail[id%capacity]; }
    void trace(const Body& me){
        if(written){
            const auto& last=at(written-1);
            const float dist=hypotf(me.x-last.x,me.z-last.z);
            if(dist<4.f) return;
            if(dist>24.f) written=0; // reset, tow or fast travel
        }
        trail[written%capacity]={me.x,me.z,me.yaw};
        ++written;
    }
};

// What the player is doing with the bike, for whoever counts tricks.
enum Trick { TRICK_NONE, TRICK_WHEELIE, TRICK_SLOW_WHEELIE, TRICK_STOPPIE, TRICK_BURNOUT, TRICK_SPIN, TRICK_CIRCLE };

struct RideFrameExtV2 {
    float rainWet=0.f, trafficHour=13.f, pursuitEscape=0.f;
    float wheelie=0.f, stoppie=0.f, driftAngle=0.f, burnout=0.f, popFlash=0.f;
    float driftScore=0.f, outrunGap=0.f, fuel=1.f;
    int32_t pursuitHeat=0, chronoSector=0, outrunRival=-1, carSignals=0;
    float shift=0.f, fork=0.f, shock=0.f;
};
static_assert(sizeof(RideFrameExtV2)==72,"RideFrameExtV2 must stay fixed-size POD");

struct Race {
    const Track*trk=nullptr; std::vector<Body> b; std::vector<Doll> doll; std::vector<Car> car; std::vector<Mind> mind; std::vector<Item> item; std::vector<Event> events; float t=0, clock=0; int laps=2, mine=0; uint32_t seed=1, tick=0;
    std::vector<GridNav> carNav, rivalNav; std::vector<Cruise> cruise;
    bool help=false, busted=false, roam=false, manualGear=false; float copAt=0, copT=0, slow=0, caught=0;
    // Underground Moto NFSU2 mode & tuning state
    int mode=MODE_CIRCUIT; float targetDist=0, startS=0;
    Tuning playerTune; int playerCrew=-1;
    static constexpr float passWindow=3.f;
    float passTime=0;
    int passChain=0;
    void breakPassChain(){ passTime=0; passChain=0; }
    float nosMultiplier() const { return 1.f+.25f*std::clamp(passChain-1,0,4); }
    float nosCharge=0, styleScore=0, slipT=0; int nearMisses=0, perfectShifts=0;
    // Rider wheelie, stoppie, clutch, dual-brake, backfire & controllable drift/slide telemetry (player 0)
    struct BalanceZone {
        float low,high,warning,limit,maxRate;
        bool steady(float angle,float rate) const {
            return angle>=low&&angle<=high&&fabsf(rate)<maxRate;
        }
    };
    static constexpr BalanceZone frontLift{.30f,.50f,.55f,.66f,.30f};
    static constexpr BalanceZone rearLift{.15f,.265f,.29f,.38f,.22f};
    // Held on purpose at low speed, the bike stands close to its balance point.
    static constexpr BalanceZone slowZone{.52f,.92f,.95f,1.02f,.45f};
    static constexpr BalanceZone noseZone{.42f,.80f,.84f,.90f,.45f};
    const BalanceZone& frontZone() const { return slowLift>.5f||hang>.5f?slowZone:frontLift; }
    const BalanceZone& rearZone() const { return noseLift>.5f?noseZone:rearLift; }
    // The rider's weight and what it does to the bike (chassis.h)
    float shift=0, shiftVel=0;   // where he sits: -1 over the tail .. 1 over the front wheel
    float hang=0;                // 0..1: he hangs off the back and holds the wheelie with his weight
    float fork=0, forkVel=0, shock=0, shockVel=0;          // how far the springs have sunk from rest (metres, + = compressed)
    float loadF=1, loadR=1;      // what each tyre carries, 1 = standing still
    float plates=0;              // the clutch: 0 = it grips, 1 = the engine is free
    float limitT=0;              // the limiter has cut the ignition for so long
    float burnRoll=0;            // the brake is off but the tyre still spins: seconds since then
    float regrip=0;              // 1..0 while a tyre that slid finds its grip again
    float skidT=0;               // how long the rear wheel has been locked in a bend
    float roadF=0, roadR=0, odo=0; bool roadKnown=false;
    float balanceTime=0;
    bool balanced() const { return balanceTime>=.2f; }
    bool highLift() const { return wheelie>frontZone().warning||stoppie>rearZone().warning; }
    // Slow riding. Every one of these has its own controls and grows from 0 to 1, so ordinary riding never meets them.
    float slowLift=0;            // on the rear wheel at walking pace: the gas lifts, the rear brake holds
    float noseLift=0;            // rolling on the front wheel: front brake with his weight forward, or with the clutch in
    float circle=0;              // the rear wheel slides round in a circle, -1 left .. 1 right
    int circleWay=0; float circleT=0;
    float spin=0;                // turning on the spot round the front wheel (rad/s, + to the right)
    float creep=0;               // the rear tyre edging out under power at speed (rad), while nothing bigger is going on
    float dip=0;                 // part of the lean that a tight bend at low speed adds, without changing the line
    Trick trick() const {
        if(b.empty()||b[0].state!=RIDING||b[0].air) return TRICK_NONE;
        if(fabsf(spin)>.6f) return TRICK_SPIN;
        if(fabsf(circle)>.45f) return TRICK_CIRCLE;
        if(wheelie>.14f) return slowLift>.5f?TRICK_SLOW_WHEELIE:TRICK_WHEELIE;
        if(stoppie>.08f) return TRICK_STOPPIE;
        return burnout>.16f?TRICK_BURNOUT:TRICK_NONE;
    }
    bool wheelieAsked=false;      // started on purpose with the clutch, not by the pull of first gear
    float popRest=0;             // seconds before an eager bike may lift its wheel on the throttle again
    float wheelie=0, wheelieVel=0, wheelieHoldT=0, stoppie=0, stoppieVel=0, forkLoad=0, clutchSlip=0, clutchRev=0;
    float frontBrakeNow=0, rearBrakeNow=0, rearSlide=0, powerSlide=0, driftAngle=0;
    static constexpr float driftWindow=1.65f;
    float counterTime=0;
    // A tyre moving a few degrees is grip at work, not a trick worth a badge.
    bool sliding() const { return (powerSlide>.18f||rearSlide>.18f)&&fabsf(driftAngle)>.09f; }
    bool controlledDrift() const { return counterTime>=.15f; }
    float driftScore=0, driftChain=0, driftMul=1.f, driftHoldT=0, driftTarget=10000.f; bool driftWallBonus=false;
    int stuntFigure=0; unsigned stuntSeen=0; float stuntTired[8]={};          // the figure being scored, those of the chain, how worn each one is (see stunt.h)
    void stuntStep(); int figureNow() const;
    float prevThrottle=0, popTimer=0, popFlash=0, wallScrapeT=0; int prevGear=1; bool wasClutch=false;
    // Realistic clutch-drop Burnout (front brake + clutch + throttle -> release clutch -> gradual spin-up) & Tire Temp (°C)
    float burnout=0, burnArm=0, burnSpin=0, tireTemp=32.f, alsBoost=0;
    float spool=0;                // pressure of the turbo, 0..1
    int shotsLeft=0; float shotWait=0, shotPower=0;          // the bangs of one burst still to come
    float rainWet=0.f; // live rain surface wetness outside sheltered tunnels (0..1)
    float trafficHour=13.f; // current 0..24h time for contextual traffic density & vehicle mix
    // Realistic fuel tank (0..1) — active in Career & Free Roam; refuel at any of the 3 Gas Stations!
    float fuel=1.f; bool fuelEnabled=false, lowFuel=false, outOfFuel=false;
    // Drag & manual shifting state
    float shiftLock=0;
    int highestGear=1;
    float shiftBoost=0, shiftMsgT=0; int shiftQuality=0; bool dragLaunch=false;
    // Replayable Checkpoint Time-Trial (Chrono) state
    static constexpr int CHRONO_SECTORS=4;
    int chronoSector=0;
    float chronoGold=0, chronoSilver=0, chronoBronze=0;
    float chronoSectorDelta=0, chronoSectorT=0;
    int chronoMedalNow() const {
        if(mode!=MODE_CHRONO||b.empty()) return 0;
        const float refT=b[0].done>0?b[0].done:clock;
        return chronoMedalFor(refT,{targetDist,chronoGold,chronoSilver,chronoBronze});
    }
    // Outrun duel state (dedicated Outrun mode OR seamless Free Roam street duel)
    int outrunRival=-1, nearRival=-1, outrunResult=0; float outrunGap=0, outrunTarget=250.f, outrunBase=0;
    int rivalInvite=-1; float rivalInviteT=0, rivalInviteCd=0;
    bool usesManualGears() const { return manualGear||mode==MODE_DRAG; }
    bool openCity() const { return trk && trk->def.biome==CITY && (mode==MODE_ROAM||mode==MODE_STUNT); }          // no course: the whole town, or the square of the stunt mission
    bool openDrag() const { return trk && trk->def.biome==CITY && !trk->nice() && mode==MODE_DRAG; }
    void start(const Track&t,int riders,float wait=0,int cars=0,uint32_t seed=1);
    void startMode(const Track&t,int mode_,int riders,float wait,int cars,uint32_t seed,float distOrLaps=0,float atS=0);
    Pursuit pursuit;
    struct Roadwork {
        bool active=false;
        int edge=-1, dir=1;
        float pos=0, len=75.f, closedLane=0, openLane=0;
        float x0=0, z0=0, x1=0, z1=0, yaw=0;
    };
    Roadwork roadwork;
    float roadworkAhead() const;
    struct Incident {
        bool active=false;
        int edge=-1, dir=1, carIdx=-1;
        float pos=0, lane=0, x=0, z=0, yaw=0;
    };
    Incident incident;
    float incidentAhead() const;
    void enablePatrol();
    // Immutable for a race, shared by the interpolated and previous frames.
    struct RivalSetup { BikeSpec bike; int nos; };
    std::shared_ptr<const std::vector<RivalSetup>> preparation;
    void prepareRivals(int mission);
    const RivalSetup* rivalSetup(int i) const {
        return preparation && i>0 && i<=int(preparation->size()) ? &(*preparation)[i-1] : nullptr;
    }
    int closestPatrol() const;
    bool patrolSeesPlayer(int i) const;
    bool isBlocker(int i) const { return i>=COP()+Pursuit::units; }
    bool isInterceptor(int i) const { return i==COP()+2&&i<int(b.size())&&b[i].who==COP(); }
    float arrestProgress() const {
        return std::clamp(caught/(b[0].state==RIDING?2.8f:PACK.arrest),0.f,1.f);
    }
    int fieldSize() const {
        int n=std::min(int(b.size()),COP());
        while(n>0&&b[n-1].state==AWAY) --n;
        return n;
    }
    template<class Vehicle> float2 relativeToPlayer(const Vehicle& other) const {
        const Body& me=b[0];
        if(!openCity()&&!openDrag()) return simd_make_float2(gap(other.s,me.s),other.d-me.d);
        const float dx=other.x-me.x, dz=other.z-me.z, sn=sinf(me.yaw), cs=cosf(me.yaw);
        return simd_make_float2(dx*sn+dz*cs,dx*cs-dz*sn);
    }
    void resetDrag(int i,float speed);
    bool challengeOutrun(int rivalIdx, float targetGap=200.f);
    void step(const Input&player);
    Input autopilot(int i,float lane,float vmax,float keen=.97f) const;
    void place(Body&k,float s,float d,float speed) const;
    void placeAt(Body&k,float x,float z,float yaw,float speed,float from=-1e9f) const;      // from = the height to look for a road at
    float3 focus(int i) const;
    float gap(float a,float b) const { float g=a-b, L=trk->len; if(g>L/2) g-=L; if(g<-L/2) g+=L; return g; }
    void fall(int i,int by,float3 push,float keepBike=.72f,float keepRider=.78f); bool strike(int i,int kind);
    Input rival(int i);
    bool soles(int i,float3*toe) const;
    void write(FILE*f,const std::vector<Event>&ev,int version=6) const; bool read(FILE*f,int body=sizeof(Body),bool items=true,int version=5,size_t extSize=0);
private:
    float rnd(){ seed^=seed<<13; seed^=seed>>17; seed^=seed<<5; return float(seed>>8)/16777216.f; }
    void move(int i,Input in); void tumble(int i); void count(int i,float s); void rank(); void contact(); void strew(); void pickups(); int anyKind(); void traffic(); void resolveCarCollisions(); bool enter(Car&c,float from,float to); void police(); void dollStep(int i,bool pull); void onFoot(const Body&k,const float3*from,float3*out,float3*toe) const; void seated(const Body&k,float3*out) const;
    Input pursueCity(int i);
    Input cruiseCity(int i);
    bool sendPatrol(int slot);
    void roadblock(bool contact);
    void resetStunts();
    void clearDrift();
    void bankDrift();
    void updateOutrun();
    void spawnGridCar(size_t idx, float minDist, float maxDist);
    void spawnGridRival(int idx);
    void initRoadwork();
    void initIncident();
};
