// Who is in the race, on what, and against what traffic. All names are made up.
#include "race.h"
#include "sound.h"
#include "exhaust.h"

int bikeRedline(int idx){
    return int(engineSpec(bikeList()[std::clamp(idx,0,BIKES())].engine).redline);
}
float idleRatio(int engine){
    const auto& e=engineSpec(engine);
    return e.idle/e.redline;
}
float bikeRpm(int bike,float ratio){
    const auto& e=engineSpec(bikeList()[std::clamp(bike,0,BIKES())].engine);
    return std::max(e.idle,std::min(ratio,1.03f)*e.redline);
}
const MotorFeel& motorFeel(int engine){
    // Triple, high-rev four, heavy V-twin, 270 degree twin, light single.
    static constexpr MotorFeel feel[]={
        {{.61f,.80f,.94f,1.02f,1.04f,.95f}, 13,16, 9,5, .32f,.59f,.94f,1.00f,1.00f},
        {{.39f,.53f,.68f, .89f,1.09f,1.06f},18,19,13,6, .54f,.68f,.985f,.91f,1.03f},
        {{.84f,1.12f,1.33f,1.32f,1.17f,.80f}, 9,10, 5,3, .24f,.46f,.85f,.72f, .95f},
        {{.70f,.92f,1.05f,1.06f,.99f,.87f}, 11,15, 8,6, .30f,.53f,.90f,1.12f,1.04f},
        {{.56f,.85f,1.08f,1.09f,.95f,.79f}, 23,26,16,9, .36f,.55f,.87f,1.28f,1.09f},
        {{.56f,.85f,1.08f,1.09f,.95f,.79f}, 23,26,16,9, .36f,.55f,.87f,1.28f,1.09f},         // the supermoto pulls like the single, only its voice is another
        {{.93f,1.20f,1.35f,1.31f,1.14f,.76f}, 8,9, 4.4f,2.7f, .23f,.44f,.83f,.70f,.98f}          // big tourer: like the heavy V-twin, fuller down low and lazier
    };
    return feel[std::clamp(engine,0,6)];
}
float MotorFeel::pullAt(float ratio) const {
    const float x=5.f*std::clamp(ratio,0.f,1.f);
    const int i=std::min(int(x),4);
    return torque[i]+(torque[i+1]-torque[i])*(x-i);
}
float freeRev(int engine,float rpm,float throttle,float dt){
    const auto& m=motorFeel(engine);
    const float idle=idleRatio(engine);
    rpm=std::max(rpm,idle);
    const float target=idle+(1.015f-idle)*std::clamp(throttle,0.f,1.f);
    return target+(rpm-target)*expf(-dt*(target>rpm?m.revUp:m.revDown));
}
const Transmission& transmission(int engine){
    // Triple, inline four, large twin, parallel twin, single.
    static constexpr Transmission boxes[]={
        {{0,.35f,.51f,.65f,.78f,.91f,1.06f},1.00f,1.00f,.075f},
        {{0,.40f,.55f,.68f,.80f,.92f,1.05f}, .90f,1.13f,.055f},
        {{0,.31f,.47f,.63f,.78f,.95f,1.12f},1.28f,1.22f,.110f},
        {{0,.32f,.48f,.63f,.77f,.91f,1.07f},1.12f, .92f,.085f},
        {{0,.30f,.45f,.60f,.75f,.90f,1.05f},1.20f, .80f,.090f},
        {{0,.30f,.45f,.60f,.75f,.90f,1.05f},1.20f, .80f,.090f},
        {{0,.32f,.48f,.64f,.79f,.95f,1.12f},1.28f,1.24f,.130f}
    };
    return boxes[std::clamp(engine,0,6)];
}

// The model and the voice that go with supermotoRide()
static BikeSpec supermoto(){
    BikeSpec B=supermotoRide(); B.id="supermoto"; B.name="MIDNIGHT SM"; B.model=B.engine=5;
    B.head={0,.985f,.430f}; B.tail={0,.935f,-.945f}; B.seat={{34,117,17},{0,100.5f,-23},{19,41,-19},.30f,-.42f}; B.plate={.832f,-.962f,.958f,-.880f};
    return B;
}
static BikeSpec bagger(){          // Romain's own touring bike
    BikeSpec B{"bagger","AZURA GLIDE 1900","Touring V-twin","Made for the long road. Short ones take it a while.",6,6, 8.0f,300,.00200f,9.2f,.82f, .74f,1.75f,1.25f};
    B.head={0,.97f,.69f}; B.tail={0,.58f,-1.05f}; B.seat={{38,113,4},{0,80,-50},{31,33,0},.10f,.05f}; B.plate={.395f,-1.302f,.43f,-1.22f};
    return B;
}
const std::vector<BikeSpec>& bikeList(){
    static const std::vector<BikeSpec> L={      // model, engine | pull, power, drag, brakes, lean | quick, tough, soft ground | lamps | grips, hips, feet, back, toes
        {"naked","BACKTALK 900","Street triple","Does everything well and nothing politely.",0,0, 9.5f,452,.00160f,10.5f,.93f, 1,1,1, {0,.920f,.635f},{0,.897f,-.862f}, {}, {.755f,-.815f,.845f,-.70f}},
        {"sport","ICEPICK 1000","Superbike","Fastest thing here. Hates corners taken late, and grass.",1,1, 10.4f,640,.00132f,11.3f,.97f, .88f,.84f,1.35f, {.105f,.742f,.800f},{0,.917f,-.802f}, {{31,94.5f,38.5f},{0,92,-34},{25,43,-33},.62f,-.42f}, {.735f,-1.105f,.80f,-.98f}},
        {"cruiser","HEARSE 1800","V-twin cruiser","Slow to turn and very hard to knock over.",2,2, 8.2f,330,.00200f,9.0f,.84f, .80f,1.60f,1.10f, {0,.856f,.560f},{0,.625f,-1.075f}, {{31,95.5f,29},{0,77.5f,-44},{25,28.5f,15},.27f,.30f}, {.470f,-1.120f,.600f,-1.03f}},
        {"scrambler","SCAPEGOAT 700","Scrambler","The grass is a shortcut.",3,3, 9.0f,385,.00196f,9.8f,.90f, 1.12f,1.05f,.30f, {0,.871f,.567f},{0,.846f,-.682f}, {{32.5f,106,26},{0,96,-30},{24,37.5f,-29},.22f,-.42f}, {.735f,-.775f,.845f,-.62f}},
        {"nineteen","NINETEEN 500","Single cylinder","Weighs nothing. Turns like a thought.",4,4, 8.8f,365,.00182f,9.8f,1.00f, 1.28f,.90f,.95f, {0,.879f,.588f},{0,.665f,-.763f}, {{31,103,22},{0,88.5f,-33},{23,36,-21},.27f,-.42f}, {.800f,-.835f,.730f,-.72f}},
        supermoto(),
        bagger(),
        {"patrol","PATROL","",  "",2,2, 9.5f,452,.00160f,10.5f,.93f, 1,1,1, {0,.856f,.560f},{0,.625f,-1.075f}, {{31,95.5f,29},{0,77.5f,-44},{25,28.5f,15},.27f,.30f}},
    };
    return L;
}
BikeSpec supermotoRide(){
    BikeSpec B{}; B.kind="Supermoto"; B.line="Front wheel up at every chance, and never above 200."; B.model=B.engine=4;
    B.pull=10.0f; B.power=365; B.drag=.00200f; B.brake=10.2f; B.lean=.98f; B.agile=1.26f; B.tough=.90f; B.dirt=.75f; B.pop=1.f; B.most=200/3.6f;
    return B;
}
float BikeSpec::top() const {
    const float free=std::min(cbrtf(power*(1+.75f*blown)/drag),speedScale()*transmission(engine).gear[6]);
    return most>0?std::min(free,most):free;
}
BikeSpec tunedBike(int idx, const Tuning& t, int crew){
    const auto& L=bikeList();
    BikeSpec B=L[std::clamp(idx,0,int(L.size())-1)];
    const int eng=std::clamp(t.level[UP_ENGINE],0,3);
    const int brk=std::clamp(t.level[UP_BRAKES],0,3);
    const int tir=std::clamp(t.level[UP_TIRES],0,3);
    const int wgt=std::clamp(t.level[UP_WEIGHT],0,3);
    static const float PWR[4]={1.f,1.08f,1.17f,1.27f};
    static const float DRG[4]={1.f,.965f,.93f,.89f};
    static const float BRK[4]={1.f,1.10f,1.21f,1.33f};
    static const float TBRK[4]={1.f,1.035f,1.075f,1.12f};
    static const float LNK[4]={1.f,1.045f,1.095f,1.15f};
    static const float AGL[4]={1.f,1.07f,1.14f,1.22f};
    static const float PUL[4]={1.f,1.09f,1.19f,1.30f};
    const float gr=std::clamp(t.gearRatio,-1.f,1.f);
    const float su=std::clamp(t.suspStiff,-1.f,1.f);
    const int sw=std::clamp(t.swingarm,0,2);
    const int bm=std::clamp(t.boostMap,0,BOOST_MAP_COUNT-1);
    static const float BM_PWR[3]={.96f,1.f,1.07f}, BM_PUL[3]={1.06f,1.f,1.04f}, BM_DRG[3]={1.01f,1.f,.975f};
    B.blown=TURBO_PULL[std::clamp(t.level[UP_TURBO],0,3)];
    B.finalDrive=1.f+.12f*gr;
    B.power *= PWR[eng] * BM_PWR[bm] * (crew==CREW_APEX ? 1.03f : 1.f);
    B.drag  *= DRG[eng] * BM_DRG[bm] * (1.f - .17f * std::max(0.f, gr));
    B.brake *= BRK[brk] * TBRK[tir];
    B.lean   = std::min(1.18f, B.lean * LNK[tir] * (1.f + .04f*su));
    B.agile *= AGL[tir] * (1.f + .07f*su) * (1.f - .03f*float(sw));         // longer swingarm trades slight agility for drag stability
    B.pull  *= PUL[wgt] * BM_PUL[bm] * (crew==CREW_JACKALS ? 1.12f : 1.f) * (1.f - .14f*gr) * (1.f + .05f*float(sw)); // -gearRatio & drag swingarm boost launch pull!
    return B;
}
BikeBench benchBike(int idx, const Tuning& t, int crew){
    const BikeSpec B=tunedBike(idx,t,crew);
    const auto& motor=motorFeel(B.engine);
    const auto& box=transmission(B.engine);
    const float idle=idleRatio(B.engine), top=B.speedScale(), v100=100.f/3.6f;
    const int turbo=std::clamp(t.level[UP_TURBO],0,3); float spool=0; auto forced=[&](float p,float v){ return std::min(B.pull*p*(1+B.blown*spool),B.power*(1+.75f*B.blown*spool)/std::max(v,8.f)); };
    // 0 -> 100 km/h geared simulation matching Race::move drivetrain equations.
    float v=0.f, thr=0.f, shiftLock=0.f, sprintT=0.f;
    int gear=1;
    const float openK=1.f-expf(-DT*motor.open);
    for(int step=1;step<=1800&&v<v100;++step){
        shiftLock=std::max(0.f,shiftLock-DT);
        float r=v/(top*box.gear[gear]);
        if(gear<6&&r>motor.fullShift){ gear++; shiftLock=box.shiftTime; r=v/(top*box.gear[gear]); }
        thr+=(1.f-thr)*openK;
        const float launch=gear==1?lerpf(idle,motor.launch,thr):idle;
        const float coupled=std::clamp(r,launch,1.03f);
        const float leverage=.68f+.40f*box.gear[1]/box.gear[gear];
        const float torque=std::min(1.16f,motor.pullAt(coupled)*leverage);
        const float revCut=shiftLock>0.f?0.f:(r>1.01f&&gear==6)?.08f:1.f;
        spool=spoolStep(spool,turbo,coupled,thr,DT);
        const float push=thr*revCut*forced(torque,v);
        const float hold=B.drag*v*v+.25f;
        v=std::max(0.f,v+(push-hold)*DT);
        sprintT=step*DT;
    }
    // 80 km/h 3rd-gear 1.0 s roll-on speed gain (km/h), matching throttle ramp from closed.
    float vr=80.f/3.6f, tr=0.f; spool=0;
    const float lev3=.68f+.40f*box.gear[1]/box.gear[3];
    for(int step=0;step<120;++step){
        tr+=(1.f-tr)*openK;
        const float r=vr/(top*box.gear[3]);
        const float coupled=std::clamp(r,idle,1.03f);
        const float torque=std::min(1.16f,motor.pullAt(coupled)*lev3);
        spool=spoolStep(spool,turbo,coupled,tr,DT);
        const float push=tr*forced(torque,vr);
        const float hold=B.drag*vr*vr+.25f;
        vr=std::max(0.f,vr+(push-hold)*DT);
    }
    // 100 -> 0 km/h dry braking distance (m) with combined front + rear brake.
    float vb=v100, stopM=0.f;
    const float brkBase=(.78f+.40f)*B.brake*ARC.brake;
    for(int step=0;step<1200&&vb>0.f;++step){
        const float decel=brkBase+B.drag*vb*vb+.25f;
        vb=std::max(0.f,vb-decel*DT);
        stopM+=vb*DT;
    }
    // True flat-road equilibrium top speed (including rolling resistance + 6th gear ceiling).
    float lo=10.f, hi=std::min(150.f,top*box.gear[6]*1.01f);
    const float lev6=.68f+.40f*box.gear[1]/box.gear[6];
    spool=turbo?1.f:0.f;
    for(int it=0;it<24;++it){
        const float mid=.5f*(lo+hi);
        const float r=mid/(top*box.gear[6]);
        const float torque=std::min(1.16f,motor.pullAt(std::clamp(r,idle,1.03f))*lev6);
        const float push=forced(torque,mid);
        const float hold=B.drag*mid*mid+.25f;
        if(push>hold) lo=mid; else hi=mid;
    }
    if(B.most>0) lo=std::min(lo,B.most);
    const float cornerR=(v100*v100)/(G*tanf(std::clamp(B.lean,.35f,1.35f))*SHARP);
    return {lo*3.6f, sprintT, (vr-80.f/3.6f)*3.6f, stopM, cornerR, B.agile, float(t.maxTanks())};
}
void seatJoints(const Seat&s,float3*o){
    const float a=s.fwd+.16f, ca=cosf(a), sa=sinf(a); auto P=[](float x,float y,float z){ return simd_make_float3(x,y,z); }; float3 hip=P(0,s.hip.y*.01f,s.hip.z*.01f), neck=hip+P(0,ca,sa)*.485f; o[0]=hip; o[1]=neck; o[2]=neck+P(0,.150f,.071f);
    auto bend=[](float3 S,float3 T,float a,float c,float3 pole){ float3 d=T-S; float L=std::max(1e-4f,simd_length(d)), m=(a+c)*.999f; if(L>m){ d*=m/L; L=m; } float3 u=d/L; float k=(a*a+L*L-c*c)/(2*L), h=sqrtf(std::max(0.f,a*a-k*k)); float3 p=pole-u*simd_dot(pole,u); return S+u*k+simd_normalize(p)*h; };
    for(int i=0;i<2;i++){ float x=i?1:-1; o[3+i]=neck+P(x*.187f,-.040f,-.019f); o[7+i]=P(x*(s.grip.x*.01f+.01f),s.grip.y*.01f+.034f,s.grip.z*.01f-.06f); o[5+i]=bend(o[3+i],o[7+i],.255f,.235f,P(x*.62f,-.80f,-.30f)); o[9+i]=hip+P(x*.081f,-.035f,.010f); o[13+i]=P(x*s.peg.x*.01f,s.peg.y*.01f,s.peg.z*.01f); o[11+i]=bend(o[9+i],o[13+i],.427f,.421f,P(x*.30f,.35f,1)); } }
static std::vector<Who>& riders(){       // skill 0..1, aggression 0..1, no weapons (pure street racing crews)
    static std::vector<Who> L={
        {"YOU",      1,   0,   FIST, 0, v3(.02f,.68f,.95f), v3(.02f,.42f,.62f), v3(.88f,.92f,.96f), "PLAYER","07", CREW_APEX},
        {"KAIRO",    .97f,.20f,FIST, 1, v3(.02f,.65f,.92f), v3(.015f,.22f,.36f),v3(.72f,.92f,1.0f), "KAIRO", "01", CREW_APEX},
        {"SPARROW",  .94f,.25f,FIST, 0, v3(.72f,.025f,.02f),v3(.48f,.018f,.016f),v3(.90f,.88f,.85f),"SPARROW","7",  CREW_REDLINE},
        {"DIESEL",   .82f,.35f,FIST, 2, v3(.82f,.46f,.02f), v3(.07f,.07f,.08f), v3(.92f,.60f,.06f), "DIESEL","88", CREW_JACKALS},
        {"MAUD",     .91f,.25f,FIST, 4, v3(.82f,.06f,.42f), v3(.46f,.03f,.26f), v3(.04f,.04f,.05f), "MAUD",  "13", CREW_PHANTOMS},
        {"NAILS",    .76f,.30f,FIST, 3, v3(.04f,.55f,.14f), v3(.03f,.28f,.08f), v3(.86f,.82f,.14f), "NAILS", "66", CREW_JACKALS},
        {"KORD",     .86f,.20f,FIST, 1, v3(.28f,.03f,.52f), v3(.16f,.02f,.30f), v3(.08f,.84f,.96f), "KORD",  "21", CREW_APEX},
        {"JINX",     .79f,.25f,FIST, 0, v3(.85f,.18f,.02f), v3(.52f,.10f,.015f),v3(.05f,.05f,.06f), "JINX",  "99", CREW_PHANTOMS},
        {"POLICE",   1,   0,   FIST, BIKES(), v3(.66f,.67f,.70f), v3(.018f,.030f,.075f),v3(.70f,.68f,.10f),"POLICE","",   -1},
    };
    return L;
}
const std::vector<Who>& riderList(){ return riders(); }
void setMe(const std::string&name,const std::string&number){ Who&w=riders()[0]; w.name=w.back=name; w.number=number; }
int carsOn(const TrackDef&d){ static const int n[4]={43,37,33,56}; static const float more=getenv("TRAFFIC")?float(atof(getenv("TRAFFIC"))):1; return int(n[d.biome&3]*more); }
const std::vector<CarSpec>& carList(){        // the last number: how much of it drives in the French town (0 = never there)
    static const std::vector<CarSpec> L={ {"saloon",4.55f,1.80f,1.50f,6,15,3}, {"hatch",4.05f,1.74f,1.52f,5,15,5}, {"sport",4.35f,1.80f,1.45f,5,15,2}, {"suv",4.35f,1.85f,1.70f,6,15,4}, {"coupe",4.40f,1.72f,1.32f,4,15,2}, {"fastback",4.50f,1.75f,1.35f,4,15,1}, {"rally",3.95f,1.75f,1.38f,4,13,2}, {"mini",3.10f,1.45f,1.36f,3,13,1}, {"muscle",4.95f,1.90f,1.30f,3,11}, {"limo",5.25f,1.88f,1.42f,2,10},
        {"offroad",4.10f,1.80f,1.80f,4,7}, {"ute",4.80f,1.80f,1.70f,4,7}, {"lifted",4.85f,1.95f,2.00f,4,6}, {"van",5.10f,2.00f,2.05f,4,15}, {"ambulance",5.50f,2.05f,2.60f,1,8}, {"lorry",6.70f,2.20f,2.90f,3,15,2}, {"armored",6.60f,2.30f,2.60f,1,10}, {"icecream",5.80f,2.20f,2.90f,1,9}, {"motorhome",7.60f,2.30f,2.80f,2,7}, {"townbus",10.2f,2.50f,3.00f,2,9,2},
        {"taxi",5.05f,1.80f,1.55f,8,8}, {"schoolbus",9.30f,2.50f,2.80f,1,3},
        // the French town's own
        {"r208",4.05f,1.75f,1.45f,0,0,7}, {"r205",3.70f,1.60f,1.37f,0,0,4}, {"compact",3.80f,1.70f,1.45f,0,0,6}, {"punto",3.85f,1.70f,1.45f,0,0,3}, {"smart",2.70f,1.56f,1.55f,0,0,4}, {"r4",3.70f,1.55f,1.75f,0,0,3}, {"p504",4.80f,1.72f,1.55f,0,0,2}, {"deuche",3.85f,1.50f,1.60f,0,0,2}, {"hvan",4.60f,2.00f,2.30f,0,0,1}, {"camion",5.80f,2.10f,2.90f,0,0,2},
        {"taxifr",4.55f,1.80f,1.62f,0,0,5}, {"police",4.35f,1.85f,1.82f,0,0,1} };
    return L;
}
// 12 Underground Moto paint finishes: bike, leathers, trim
const std::vector<Paint>& paintList(){
    static const std::vector<Paint> L={
        {"CRIMSON",      v3(.54f,.016f,.012f), v3(.42f,.012f,.010f), v3(.72f,.70f,.68f)},
        {"NEON ORANGE",  v3(.86f,.130f,.006f), v3(.70f,.095f,.006f), v3(.03f,.03f,.03f)},
        {"ACID YELLOW",  v3(.78f,.520f,.012f), v3(.60f,.38f,.012f),  v3(.03f,.03f,.03f)},
        {"TOXIC GREEN",  v3(.045f,.32f,.060f), v3(.030f,.18f,.040f), v3(.72f,.70f,.55f)},
        {"ELECTRIC BLUE",v3(.015f,.14f,.58f),  v3(.012f,.09f,.38f),  v3(.76f,.80f,.84f)},
        {"MIDNIGHT PURP",v3(.18f,.022f,.36f),  v3(.12f,.016f,.24f),  v3(.72f,.68f,.78f)},
        {"PEARL WHITE",  v3(.74f,.73f,.70f),   v3(.56f,.55f,.52f),   v3(.04f,.62f,.82f)},
        {"STEALTH BLACK",v3(.014f,.015f,.018f),v3(.026f,.026f,.030f),v3(.04f,.72f,.92f)},
        {"HOT MAGENTA",  v3(.76f,.030f,.34f),  v3(.48f,.022f,.22f),  v3(.85f,.82f,.86f)},
        {"CYBER CYAN",   v3(.020f,.54f,.76f),  v3(.015f,.32f,.48f),  v3(.92f,.96f,.98f)},
        {"GOLD CHROME",  v3(.84f,.54f,.045f),  v3(.48f,.30f,.025f),  v3(.04f,.04f,.05f)},
        {"GUNMETAL",     v3(.14f,.16f,.19f),   v3(.09f,.10f,.12f),   v3(.90f,.24f,.04f)},
        // the gangs' own, unlocked by rank (GANG_PAINT in contracts.h)
        {"AZURA BAY MC",   v3(.005f,.35f,.70f),  v3(.010f,.075f,.150f), v3(.92f,.96f,.98f)},
        {"RIVIERA KINGS",  v3(.24f,.006f,.020f), v3(.150f,.006f,.018f), v3(.86f,.54f,.08f)},
        {"ASPHALT RATZ",   v3(.87f,.17f,.004f),  v3(.240f,.060f,.003f), v3(.03f,.03f,.03f)},
        {"VIPER SYNDICATE",v3(.045f,.59f,.042f), v3(.012f,.130f,.028f), v3(.42f,.06f,.86f)}
    };
    return L; }
int paintOf(int bike){ static const int d[7]={9,6,7,3,1,7,7}; return bike>=0&&bike<7?d[bike]:0; }
