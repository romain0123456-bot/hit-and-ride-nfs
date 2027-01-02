// Underground Moto race simulation: Circuit, Sprint, Drag (manual shift), Outrun (1v1 duel) & Free Roam. Pure C++, 120 Hz, zero Road Rash combat.
#include "race.h"
#include "chassis.h"
#include "exhaust.h"
#include "stunt.h"
#include <optional>
#include "citygrid.h"
static float mix(float a,float b,float k){ return a+(b-a)*k; }
static float ease(float rate){ return 1-expf(-DT*rate); }
Feel FEEL; Pack PACK; Arcade ARC;

void Race::place(Body&k,float s,float d,float speed) const {
    float3 p=trk->at(s,d); const Body o=k; k={}; k.bike=o.bike; k.gear=o.gear; k.wheel=o.wheel; k.lap=o.lap; k.sect=o.sect; k.place=o.place; k.lapT0=o.lapT0; k.last=o.last; k.best=o.best; k.done=o.done; k.who=o.who; k.weapon=FIST; k.falls=o.falls; k.kos=0; k.tanks=o.tanks; k.shield=0; k.hp=1; k.safe=2;
    float hf=trk->at(s+.73f,d).y, hr=trk->at(s-.73f,d).y; k.x=p.x; k.z=p.z; k.y=(hf+hr)/2; k.grade=atan2f(hf-hr,1.46f); k.s=trk->wrapS(s); k.d=d; k.hint=trk->wrap(int(k.s/trk->ds)); k.yaw=trk->dir(k.hint); k.speed=speed; k.prog=o.prog;
}
void Race::placeAt(Body&k,float x,float z,float yaw,float speed,float from) const {
    const Body o=k; k={}; k.bike=o.bike; k.gear=o.gear; k.wheel=o.wheel; k.lap=o.lap; k.sect=o.sect; k.place=o.place; k.lapT0=o.lapT0; k.last=o.last; k.best=o.best; k.done=o.done; k.who=o.who; k.weapon=FIST; k.falls=o.falls; k.kos=0; k.tanks=o.tanks; k.shield=0; k.hp=1; k.safe=2;
    auto q=trk->project(x,z,-1);
    float sx=sinf(yaw)*.73f, sz=cosf(yaw)*.73f;
    float hf=trk->ground(x+sx,z+sz,q,from), hr=trk->ground(x-sx,z-sz,q,from);
    k.x=x; k.z=z; k.y=(hf+hr)/2; k.grade=atan2f(hf-hr,1.46f);
    k.s=q.s; k.d=q.d; k.hint=q.i; k.yaw=yaw; k.speed=speed; k.prog=o.prog;
}
void Race::start(const Track&tr,int riders,float wait,int cars,uint32_t sd){
    startMode(tr, roam ? MODE_ROAM : MODE_CIRCUIT, riders, wait, cars, sd, 0, 0);
}
void Race::startMode(const Track&tr,int mode_,int riders,float wait,int cars,uint32_t sd,float distOrLaps,float atS){
    trk=&tr; mode=std::clamp(mode_,0,MODE_COUNT-1); roam=(mode==MODE_ROAM); startS=tr.wrapS(atS);
    if(tr.def.biome==CITY) enterCity(tr.def.id);
    pursuit={};
    preparation.reset();
    t=copAt=copT=slow=caught=0; tick=0; clock=-wait; busted=false; seed=sd?sd:1; events.clear();
    breakPassChain();
    nosCharge=0; styleScore=0; slipT=0; nearMisses=0; perfectShifts=0;
    resetStunts(); clutchSlip=0; clutchRev=0;
    frontBrakeNow=0; rearBrakeNow=0; prevThrottle=0; popTimer=0; popFlash=0; wallScrapeT=0; prevGear=1; wasClutch=false;
    burnout=0; burnArm=0; burnSpin=0; tireTemp=32.f; alsBoost=0; spool=0; shotsLeft=0; shotWait=0;
    fuel=std::clamp(fuel,0.f,1.f); lowFuel=fuelEnabled&&(fuel<.18f); outOfFuel=fuelEnabled&&(fuel<=.0001f);
    driftScore=0; driftTarget=10000.f;
    shiftLock=0; highestGear=1;
    shiftBoost=0; shiftMsgT=0; shiftQuality=0; dragLaunch=false;
    chronoSector=0; chronoGold=chronoSilver=chronoBronze=0; chronoSectorDelta=0; chronoSectorT=0;
    outrunRival=-1; nearRival=-1; outrunResult=0; outrunGap=0; outrunTarget=250.f; outrunBase=0;
    rivalInvite=-1; rivalInviteT=0; rivalInviteCd=0;
    incident={};
    if(mode==MODE_CIRCUIT){ laps=distOrLaps>=1.f?int(distOrLaps):tr.def.laps; targetDist=0; }
    else if(mode==MODE_SPRINT){ laps=0; targetDist=distOrLaps>400.f?distOrLaps:std::min(tr.len*.58f,3600.f); }
    else if(mode==MODE_DRAG){ laps=0; targetDist=openDrag()?(distOrLaps>350.f?std::min(distOrLaps,970.f):970.f):(distOrLaps>350.f?distOrLaps:1000.f); }
    else if(mode==MODE_OUTRUN){ laps=0; targetDist=0; outrunTarget=distOrLaps>60.f?distOrLaps:250.f; }
    else if(mode==MODE_DRIFT){ laps=0; targetDist=2200.f; driftTarget=distOrLaps>1000.f?distOrLaps:10000.f; }
    else if(mode==MODE_STUNT){ laps=0; targetDist=0; driftTarget=distOrLaps>500.f?distOrLaps:6000.f; riders=1; }
    else if(mode==MODE_CHRONO){
        const ChronoTargets ct=chronoTargetsFor(tr.def.id, distOrLaps);
        laps=0; targetDist=ct.dist; chronoGold=ct.gold; chronoSilver=ct.silver; chronoBronze=ct.bronze;
    }
    else { laps=0; targetDist=0; }

    riders=std::clamp(riders,1,int(riderList().size()));
    b.assign(riders,{}); mind.assign(riders,{}); doll.assign(riders,{}); rivalNav.assign(riders,{}); cruise.assign(riders,{});
    const int cop=(riders>COP()&&mode!=MODE_ROAM&&mode!=MODE_DRAG&&mode!=MODE_DRIFT&&mode!=MODE_CHRONO&&mode!=MODE_STUNT)?COP():-1;
    const int grid=cop>0?cop:riders;
    for(int i=0;i<riders;i++){
        b[i].who=i; b[i].bike=i?riderList()[i].bike:mine; b[i].weapon=FIST; b[i].hp=1; b[i].safe=0;
        if(i==cop||(i==COP()&&cop<0)){ b[i].state=AWAY; continue; }
        if(i>0) b[i].tanks=1;
        if(openDrag()&&i==1){
            for(int j=1;j<COP();++j) if(riderList()[j].name=="DIESEL"){
                b[i].who=j; b[i].bike=riderList()[j].bike; break;
            }
        }
        Mind&m=mind[i]; m.habit=rnd()*2-1; m.late=.06f+.32f*rnd()*(1.15f-riderList()[b[i].who].skill); m.rest=9+16*rnd();
        if(mode==MODE_STUNT){ placeAt(b[0],stunt::START_X,stunt::START_Z,stunt::START_YAW,0.f); b[0].prog=0; std::fill(std::begin(stuntTired),std::end(stuntTired),0.f); }
        else if(mode==MODE_DRAG){
            const float lane=i==0?-2.2f:2.2f;
            if(openDrag()){
                placeAt(b[i], CityGrid::DRAG_X0+16.f, CityGrid::DRAG_Z+lane, 1.5707963f, 0.f);
            } else {
                place(b[i],startS,lane,0);
            }
            b[i].prog=0; b[i].gear=1; m.lane=lane; m.late=.04f+.10f*rnd();
        } else if(mode==MODE_OUTRUN){
            const float ahead=i==0?0.f:10.f, lane=i==0?-1.8f:1.8f;
            place(b[i],startS+ahead,lane,24.f); b[i].prog=ahead; b[i].gear=3; m.lane=lane;
            if(i==1) outrunRival=1;
        } else if(mode==MODE_ROAM){
            if(i==0){
                if(openCity()&&atS==0.f){
                    float sx, sz, syaw; cityGrid().startPose(sx, sz, syaw);
                    placeAt(b[0], sx, sz, syaw, 0.f);
                } else place(b[0],startS,0.f,0.f);
                b[0].prog=0; m.lane=0;
            } else if(openCity()){
                spawnGridRival(i);
            } else {
                const float off=160.f+float(i-1)*(tr.len/std::max(1,grid-1))*.82f;
                const float lane=(i&1)?2.2f:-2.2f;
                place(b[i],startS+off,lane,28.f); b[i].prog=off; b[i].gear=3; m.lane=lane;
            }
        } else {
            // CIRCUIT, SPRINT & STREET X / DRIFT: staggered street grid behind startS
            const int slot=i==0?grid-1:i-1; const float back=8+4.6f*slot;
            float side=slot%2?-1.9f:1.9f; if(!tr.own.empty()) side=lerpf(tr.val(tr.own,startS-back),std::min(tr.val(tr.kerbR,startS-back),tr.def.half-1.f),slot%2?.15f:.85f);          // in town, both rows on our side of the street
            place(b[i],startS-back,side,0); b[i].prog=-back; m.lane=b[i].d;
        }
    }
    if(mode==MODE_OUTRUN&&outrunRival>0) outrunBase=0;          // rival starts 10 m ahead; player must reach +250 m
    // Traffic setup (6 outer-lane cars on 1000m Drag strip; 8 in Drift; 10 in Chrono)
    const std::string way=tr.def.route; const bool closed=way=="saleya"||way=="medecin"||way=="gare"||way=="mathis";          // no car drives on these
    const int nCars=closed||mode==MODE_STUNT?0:openDrag()?std::min(cars,6):(mode==MODE_DRAG||mode==MODE_CHRONO?std::min(cars,10):(mode==MODE_DRIFT?std::min(cars,8):cars));
    car.assign(nCars,{}); carNav.assign(nCars,{});
    const auto&CL=carList(); auto fits=[&](int m){ return CL[m].where>>tr.def.biome&1?CL[m].share:0; }; int kinds=0; for(int m=0;m<int(CL.size());m++) kinds+=fits(m);
    for(int i=0;i<nCars;i++){ Car&c=car[i]; c.way=i%2&&!tr.nice()?-1:1; c.want=c.v=13+7*rnd(); int r=int(rnd()*kinds); while(r>=fits(c.model)) r-=fits(c.model++); c.tint=int(rnd()*97); c.hint=-1; c.s=-1; }
    if(openDrag()){
        const CityGrid& G=cityGrid();
        for(size_t i=0;i<car.size();i++){
            Car& c=car[i];
            const float cx=CityGrid::DRAG_X0+220.f+float(i)*125.f;
            const float cz=CityGrid::DRAG_Z+((i&1)?5.4f:-5.4f);
            c.x=cx; c.z=cz; c.y=G.elevation(cx,cz)+.036f;
            c.way=(i&1)?-1:1; c.yaw=(c.way>0)?1.5707963f:-1.5707963f;
            c.v=c.want=12.f+4.f*rnd(); c.s=0; c.d=0; c.hint=0;
        }
    } else if(mode==MODE_STUNT){ roadwork={}; incident={};
    } else if(openCity()){
        initRoadwork();
        initIncident();
        const size_t activeCars=car.empty()?0:std::clamp<size_t>(size_t(roundf(float(car.size())*trafficDensity(trafficHour))),1,car.size());
        for(size_t i=0;i<car.size();++i){
            if(incident.active&&int(i)==incident.carIdx) continue;
            if(i<activeCars) spawnGridCar(i,65.f,380.f);
            if(car[i].hint<0){ car[i].x=1e6f; car[i].z=1e6f; car[i].v=0.f; }
        }
    } else { roadwork={}; incident={}; for(auto&c:car) enter(c,c.way>0?230:250,AHEAD); }
    copAt=(cop>0&&(mode==MODE_CIRCUIT||mode==MODE_SPRINT))?PACK.first+45*rnd():0;
    item.clear();
    // Give the player full starting NOS bottles according to the NOS stage of the garage
    b[0].tanks=playerTune.maxTanks();
}

// The police has a fixed replay slot. Keep unused slots out of the grid and standings.
void Race::enablePatrol(){
    if(mode!=MODE_CIRCUIT&&mode!=MODE_SPRINT&&!openCity()) return;
    const int first=int(b.size()), count=COP()+Pursuit::units+(openCity()?Pursuit::blockers:0);
    b.resize(count); doll.resize(count); mind.resize(count); rivalNav.resize(count);
    for(int i=first;i<count;++i){
        b[i].state=AWAY; b[i].who=std::min(i,COP()); b[i].bike=riderList()[b[i].who].bike;
    }
    if(openCity()){ copAt=0; return; }
    copAt=std::min(PACK.first+45*rnd(),mode==MODE_SPRINT?targetDist/95.f:55.f);
}

void Race::resetDrag(int i,float speed){
    Body& k=b[i];
    const float progress=std::clamp(k.prog,0.f,targetDist-1.f);
    placeAt(k,CityGrid::DRAG_X0+16.f+progress,CityGrid::DRAG_Z+mind[i].lane,1.5707963f,speed);
    k.prog=progress;
    if(!i) resetStunts();
    events.push_back({RESET,i,1});
}

bool Race::challengeOutrun(int rivalIdx, float targetGap){
    if(mode!=MODE_ROAM||outrunRival>0||rivalIdx<=0||rivalIdx>=fieldSize()) return false;
    if(b[rivalIdx].state!=RIDING||b[0].state!=RIDING) return false;
    outrunRival=rivalIdx; outrunTarget=targetGap; outrunResult=0;
    outrunBase=b[0].prog-b[rivalIdx].prog; outrunGap=0;
    rivalInvite=-1; rivalInviteT=0; rivalInviteCd=12.f;
    b[0].tanks=std::max(b[0].tanks,1);
    b[rivalIdx].tanks=std::max(b[rivalIdx].tanks,1);
    events.push_back({HORN,0,1}); events.push_back({GO,-1,1});
    return true;
}

float3 Race::focus(int i) const { const Body&k=b[i]; if(k.state==RIDING||k.state==MOUNT||k.state==AWAY||doll.empty()) return v3(k.x,k.y,k.z); return doll[i].p[0]-v3(0,.45f,0); }

void Race::resetStunts(){
    wheelieAsked=false; popRest=0;
    wheelie=wheelieVel=wheelieHoldT=stoppie=stoppieVel=forkLoad=balanceTime=0;
    driftAngle=rearSlide=powerSlide=0;
    slowLift=noseLift=circle=circleT=spin=dip=creep=0; circleWay=0;
    hang=fork=forkVel=shock=shockVel=plates=limitT=burnRoll=regrip=skidT=0; loadF=loadR=1; roadKnown=false;
    clearDrift();
}
void Race::clearDrift(){
    counterTime=0; driftChain=0; driftMul=1; driftHoldT=0; driftWallBonus=false; stuntSeen=0;
}
void Race::bankDrift(){
    driftScore+=driftChain*driftMul;
    styleScore+=driftChain*.25f;
    clearDrift();
}

// the figure the rider is doing right now
int Race::figureNow() const {          // the tricks of the bike (Race::trick), plus the ordinary slide
    const float v=fabsf(b[0].speed);
    switch(trick()){
        case TRICK_SPIN: return stunt::SPIN;
        case TRICK_CIRCLE: return stunt::CIRCLE;
        case TRICK_SLOW_WHEELIE: return stunt::SLOW_WHEELIE;
        case TRICK_WHEELIE: return v>1.5f?stunt::WHEELIE:stunt::NONE;
        case TRICK_STOPPIE: return v>1.5f?stunt::STOPPIE:stunt::NONE;
        case TRICK_BURNOUT: return stunt::BURNOUT;
        default: return sliding()&&v>4.f?stunt::SLIDE:stunt::NONE;
    }
}
void Race::stuntStep(){
    stuntFigure=0;
    if(mode!=MODE_STUNT||b.empty()) return;
    Body&k=b[0];
    if(clock<0||k.done) return;
    if(k.state!=RIDING) clearDrift();          // a fall loses the chain
    else if(stunt::outside(k.x,k.z)<=0) stuntFigure=figureNow();          // points only count on the square
    if(stuntFigure){
        stuntSeen|=1u<<stuntFigure; int kinds=0; for(unsigned q=stuntSeen;q;q>>=1) kinds+=q&1;
        static_assert(stunt::FIGURES==sizeof stuntTired/sizeof *stuntTired,"one wear for each figure");
        for(int f=1;f<stunt::FIGURES;f++) stuntTired[f]=f==stuntFigure?std::min(stunt::FRESH*2,stuntTired[f]+DT):std::max(0.f,stuntTired[f]-DT*stunt::RECOVER);
        driftMul=std::min(4.f,1.f+.5f*(kinds-1)); driftChain+=stunt::PTS[stuntFigure]*stunt::pays(stuntTired[stuntFigure])*DT; driftHoldT=driftWindow;
    } else if(driftChain>0.f&&(driftHoldT-=DT)<=0.f) bankDrift();
    if(clock>=stunt::TIME){ bankDrift(); k.done=clock; events.push_back({FINISH,0,clock}); }
}

// laps, sprint/drag/drift distance finish, thirds of a lap
void Race::count(int i,float s){
    Body&k=b[i]; const Track&T=*trk;
    if(openDrag()) k.prog=std::max(0.f, k.x-(CityGrid::DRAG_X0+16.f));
    else k.prog+=gap(s,k.s);
    k.s=s; if(k.done||clock<0||i>=COP()) return;
    if(mode==MODE_CHRONO){
        if(targetDist>0){
            while(chronoSector<CHRONO_SECTORS-1&&k.prog>=targetDist*float(chronoSector+1)/float(CHRONO_SECTORS)){
                const float gateDist=targetDist*float(chronoSector+1)/float(CHRONO_SECTORS);
                const float at=std::max(0.f,clock-(k.prog-gateDist)/std::max(1.f,k.speed));
                const float goldSplit=chronoGold*float(chronoSector+1)/float(CHRONO_SECTORS);
                chronoSectorDelta=at-goldSplit; chronoSectorT=2.8f; chronoSector++;
                events.push_back({SPLIT,i,at});
            }
            if(k.prog>=targetDist){
                const float at=std::max(0.f,clock-(k.prog-targetDist)/std::max(1.f,k.speed));
                k.done=at; chronoSector=CHRONO_SECTORS;
                events.push_back({FINISH,i,at});
            }
        }
        return;
    }
    if(mode==MODE_SPRINT||mode==MODE_DRAG||mode==MODE_DRIFT||mode==MODE_STUNT){
        if(targetDist>0&&k.prog>=targetDist){
            if(i==0&&driftChain>0.f) bankDrift();
            float at=clock-(k.prog-targetDist)/std::max(1.f,k.speed);
            k.done=at; events.push_back({FINISH,i,at});
        }
        return;
    }
    if(mode==MODE_OUTRUN) return;
    if(k.sect<2&&k.prog>=(k.lap+(k.sect+1)/3.f)*T.len){ k.sect++; events.push_back({SPLIT,i,clock-k.lapT0}); }
    if(k.prog>=(k.lap+1)*T.len){
        float at=clock-(k.prog-(k.lap+1)*T.len)/std::max(1.f,k.speed); k.last=at-k.lapT0; k.best=k.best>0?std::min(k.best,k.last):k.last; k.lapT0=at; k.lap++; k.sect=0; events.push_back({LAP,i,k.last});
        if(laps>0&&k.lap>=laps){ k.done=at; events.push_back({FINISH,i,at}); }
    }
}
static void sideways(const Track&T,Body&k,float m){ float2 r=simd_make_float2(T.t[k.hint].y,-T.t[k.hint].x); k.x+=r.x*m; k.z+=r.y*m; k.d+=m; }

void Race::move(int i,Input in){
    Body&k=b[i]; const Track&T=*trk;
    // Keep the rider's live adjustments. Opponents never need to copy the
    // model names or rebuild a tuning profile in the 120 Hz physics loop.
    const RivalSetup* setup=rivalSetup(i);
    std::optional<BikeSpec> player;
    if(i==0) player.emplace(tunedBike(k.bike,playerTune,playerCrew));
    const BikeSpec& B=player?*player:setup?setup->bike:bikeList()[k.bike];
    const float H=T.def.half, v=k.speed;
    const auto& motor=motorFeel(B.engine);
    const float idle=idleRatio(B.engine);
    if(i==0){ shiftLock=std::max(0.f,shiftLock-DT); shiftBoost=std::max(0.f,shiftBoost-DT); shiftMsgT=std::max(0.f,shiftMsgT-DT); }
    const float cl=(i==0&&in.manual)?std::clamp(in.clutch,0.f,1.f):0.f;
    const bool clutchHeld=cl>.5f;
    const float carve=i==0?k.lean-dip:k.lean;      // the lean that turns the bike
    const float gasHand=i==0&&outOfFuel?0.f:in.throttle;
    // The engine without load does what the throttle says and nothing more: shut, it falls to its idle; open, the crankshaft climbs at its own pace to the limiter.
    auto uncoupledRpm=[&](){
        if(i) return freeRev(B.engine,k.rpm,in.throttle,DT);
        if((limitT-=DT)>0) return std::max(idle,k.rpm-.85f*DT);
        const float rpm=freeRev(B.engine,k.rpm,std::min(gasHand,k.throttle+.02f),DT);
        if(rpm>=1.004f) limitT=.055f;          // against the limiter the needle trembles
        return rpm;
    };
    if(i==0){ // the rider moves: he takes a good quarter of a second from one end to the other
        const float want=in.manual&&!k.air?std::clamp(in.weight,-1.f,1.f):0.f;
        shiftVel+=(110.f*(want-shift)-19.f*shiftVel)*DT; shift=std::clamp(shift+shiftVel*DT,-1.f,1.f);
        if(clutchHeld) plates=mix(plates,1.f,ease(34)); else plates=std::max(0.f,plates-DT/.26f);
    }
    if(clock<0){
        k.throttle=mix(k.throttle,in.throttle,ease(in.throttle>k.throttle?motor.open:motor.close));
        if(i==0&&in.manual){
            float fb0=in.frontBrake; if(fb0<=0&&in.rearBrake<=0&&in.brake>0) fb0=in.brake;
            const bool cl0=in.clutch>.5f;
            frontBrakeNow=mix(frontBrakeNow,fb0,ease(22)); clutchSlip=mix(clutchSlip,in.clutch,ease(20));
            if(fb0>.45f&&cl0&&in.throttle>.25f){ burnArm=std::min(1.f,burnArm+DT*2.6f); }
            else if(fb0>.45f&&!cl0&&in.throttle>.25f&&(burnArm>.18f||burnout>.02f)){
                if(burnout<.08f) burnout=.08f;
                burnout+=(std::clamp(in.throttle,0.1f,1.f)-burnout)*std::min(1.f,DT*.95f);
                burnSpin=fmodf(burnSpin+(7.f+54.f*burnout)*DT,6.2831853f);
                tireTemp=std::min(130.f,tireTemp+(16.f+24.f*burnout)*DT);
                k.shake=std::min(1.f,burnout*.28f);
            } else { burnout=std::max(0.f,burnout-DT*3.f); burnArm=std::max(0.f,burnArm-DT*1.4f); }
            wasClutch=cl0;
        }
        // On grid (especially Drag): smooth rev building for Launch Control (or burnout spin)
        k.rpm=uncoupledRpm();
        fork+=(.045f*frontBrakeNow-fork)*ease(9); shock+=(.02f*burnout-shock)*ease(9);
        k.brake=0; return;
    }
    if(i==0&&mode==MODE_DRAG&&!dragLaunch&&in.manual&&!outOfFuel){
        dragLaunch=true; burnout=0; burnArm=0;
        const float swDamp=1.f-.28f*float(std::clamp(playerTune.swingarm,0,2));
        const float warmBonus=sstep(55.f,92.f,tireTemp)*.12f;
        if(k.rpm>=.58f&&k.rpm<=.88f){
            shiftBoost=.45f+warmBonus; shiftQuality=2; shiftMsgT=1.5f; perfectShifts++;
            wheelieVel+=1.35f*swDamp;
            nosCharge=std::min(100.f,nosCharge+20.f);
            events.push_back({PERFECT_SHIFT,0,0});
        } else if(k.rpm>.88f){
            shiftQuality=-2; shiftMsgT=1.2f; wheelieVel+=1.75f*swDamp; events.push_back({BAD_SHIFT,0,0});
        }
    }
    for(float*q:{&k.cool,&k.sore,&k.safe,&k.shield,&k.nitro}) *q=std::max(0.f,*q-DT);
    k.hp=1.f; k.wob*=expf(-1.8f*DT); k.shove*=expf(-4.8f*DT); k.weapon=FIST; k.act=0;
    const bool open=openCity()||openDrag(), isCity=(T.def.biome==CITY);
    auto q=T.project(k.x,k.z,k.hint); float th=atan2f(lerpf(T.t[q.i].x,T.t[T.wrap(q.i+1)].x,.5f),lerpf(T.t[q.i].y,T.t[T.wrap(q.i+1)].y,.5f)), e=remainderf(k.yaw-th,6.2831853f), a=fabsf(q.d);
    const bool sheltered=isCity?cityGrid().inTunnel(k.x,k.z):T.roofed(q.s);
    const float roadWet=sheltered?0.f:std::max(T.def.wet,rainWet);
    const float wetLoss=sstep(.55f,.95f,roadWet);
    k.off=isCity?cityGrid().roughness(k.x,k.z,k.y):sstep(H+.1f,H+2.2f,a);
    const bool onStage=mode==MODE_STUNT&&stunt::outside(k.x,k.z)<=0; if(onStage) k.off=0;          // the paving of the square grips like the road
    const float soft=std::min(1.2f,k.off*B.dirt);
    if(i==0&&help&&!k.done&&mode!=MODE_DRAG&&!open){ float lim=T.val(T.vmax,k.s+v*.10f)*1.01f, over=v-lim; if(over>0){ in.brake=std::max(in.brake,std::clamp(over*.30f,0.f,1.f)); if(over>.8f) in.throttle=0; else in.throttle=std::min(in.throttle,.4f); } }
    // Balanced arcade rubber-banding in Circuit & Sprint (exciting pack duels, never unfair!)
    float boost=1;
    if(i&&i<COP()&&!k.done&&mode!=MODE_ROAM&&mode!=MODE_DRAG&&mode!=MODE_DRIFT&&mode!=MODE_CHRONO) boost=1+.21f*std::clamp((b[0].prog-k.prog)/260,0.f,1.f)-.18f*std::clamp((k.prog-b[0].prog-55)/380,0.f,1.f);
    if(setup) boost=std::min(boost,1.08f); // do not stack the full catch-up bonus with engine upgrades
    if(i>=COP()) boost=1.17f+.05f*pursuit.heat;
    const auto& box=transmission(B.engine);
    const auto& gear=box.gear;
    const float top=B.speedScale(), av=fabsf(v);
    const int oldGear=k.gear;
    float r=av/(top*gear[k.gear]);
    const bool manualShift=(i==0&&in.manual&&!k.done&&usesManualGears());
    if(manualShift){
        if(shiftLock<=0&&in.shiftUp&&k.gear<6){
            const bool fresh=k.gear+1>highestGear;
            highestGear=std::max(highestGear,k.gear+1);
            if(mode==MODE_DRAG&&fresh&&!outOfFuel){
                if(r>=.80f&&r<=.965f){
                    shiftBoost=.38f+(playerCrew==CREW_JACKALS?.08f:0.f); shiftQuality=2; shiftMsgT=1.35f; perfectShifts++;
                    nosCharge=std::min(100.f,nosCharge+24.f*(playerCrew==CREW_APEX?1.15f:1.f));
                    events.push_back({PERFECT_SHIFT,0,float(k.gear)});
                } else if(r>=.66f&&r<.80f){
                    shiftBoost=.14f; shiftQuality=1; shiftMsgT=1.0f;
                } else {
                    shiftQuality=r>.965f?-2:-1; shiftMsgT=1.0f; events.push_back({BAD_SHIFT,0,float(k.gear)});
                }
            } else if(mode!=MODE_DRAG&&fresh&&!outOfFuel&&r>=.78f&&r<=.97f){
                shiftBoost=.16f; shiftQuality=1;
            }
            k.gear++;
        } else if(shiftLock<=0&&in.shiftDown&&k.gear>1&&av<top*gear[k.gear-1]*1.05f){ k.gear--; shiftBoost=0; }
        else if(shiftLock<=0&&k.gear>1&&av<top*gear[k.gear-1]*.40f){ k.gear--; }
    } else if((i!=0||shiftLock<=0)&&in.clutch<=.5f){
        // Compare both thresholds in the lower gear to avoid hunting.
        // Respond to the rider's request before engine inertia catches up.
        // Otherwise opening the throttle at corner exit can cause a short
        // upshift followed immediately by a downshift and two cuts in drive.
        const float demand=i==0&&in.manual?std::max(k.throttle,in.throttle):k.throttle;
        const float up=lerpf(motor.cruiseShift,motor.fullShift,sstep(.24f,.94f,demand));
        if(r>up&&k.gear<6&&in.throttle>.12f) k.gear++;
        else if(k.gear>1&&av<top*gear[k.gear-1]*(up-.19f)) k.gear--;
    }
    r=av/(top*gear[k.gear]);
    if(i==0&&k.gear!=oldGear) shiftLock=box.shiftTime;
    const bool overRev=r>1.01f&&(manualShift||k.gear==6);

    // Clutch, separated Front / Rear Brakes & Realistic 4-Step Clutch-Drop Burnout (player 0)
    float fb=in.frontBrake, rb=in.rearBrake;
    const Chassis& frame=chassis(B.model);
    const Balance poise(frame,i==0?shift:0.f,i==0?.08f*std::clamp(playerTune.swingarm,0,2):0.f);
    if(fb<=0&&rb<=0&&in.brake>0){ fb=in.brake; rb=in.brake*.45f; }
    bool burningNow=false, burnStage=false;
    if(i==0){
        clutchSlip=mix(clutchSlip,cl,ease(20));
        frontBrakeNow=mix(frontBrakeNow,fb,ease(22));
        rearBrakeNow=mix(rearBrakeNow,rb,ease(22));
        popFlash=std::max(0.f,popFlash-DT*6.5f);
        alsBoost=std::max(0.f,alsBoost-DT);
        burnStage=(in.manual&&fb>.45f&&clutchHeld&&in.throttle>.25f&&av<3.5f&&!k.air&&k.off<.35f);
        if(clutchHeld){
            // Engine free-revs while clutch is pulled; store flywheel energy for clutch-kick wheelie OR burnout staging!
            k.rpm=uncoupledRpm();
            clutchRev=mix(clutchRev,std::clamp((k.rpm-std::min(r,.85f))*1.55f,0.f,1.f),ease(30));
            if(burnStage&&k.rpm>.45f) burnArm=std::min(1.f,burnArm+DT*2.6f);
            else burnArm=std::max(0.f,burnArm-DT*1.6f);
            burnout=std::max(0.f,burnout-DT*3.2f);
        } else {
            // 1. Realistic Burnout: front brake held + throttle ON + clutch released after staging -> rear tire begins spinning gently then builds!
            if(in.manual&&fb>.45f&&in.throttle>.25f&&av<4.2f&&!k.air&&k.off<.35f&&(burnArm>.18f||burnout>.02f||(shift>.5f&&in.throttle>.6f&&av<1.5f))){          // his weight off the rear wheel, and it spins without the clutch
                burningNow=true; burnRoll=0;
                burnArm=1.f;
                if(burnout<.08f) burnout=.08f;                                                  // gentle initial tire bite/slip!
                const float targetBurn=std::clamp(in.throttle*(.82f+.18f*sstep(35.f,85.f,tireTemp)),.10f,1.f);
                burnout+=(targetBurn-burnout)*std::min(1.f,DT*(targetBurn>burnout?.85f:2.2f));  // smooth progressive ramp-up!
                burnSpin=fmodf(burnSpin+(7.f+56.f*burnout*(.35f+.65f*in.throttle))*DT,6.2831853f);
                tireTemp=std::min(130.f,tireTemp+(14.f+26.f*burnout)*DT);
                const float burnRpm=std::clamp(.36f+.62f*in.throttle*(.48f+.52f*burnout),.22f,1.02f);
                k.rpm=mix(k.rpm,burnRpm,ease(9.f));
                if(!k.done&&clock>0){
                    nosCharge=std::min(100.f,nosCharge+5.5f*burnout*DT*(playerCrew==CREW_APEX?1.15f:1.f));
                    styleScore+=32.f*burnout*DT;
                }
            } else {
                // The brake let go and the gas still open: the tyre goes on spinning under the bike, pushes it away with less than its full grip,
                // and bites again little by little while the tail looks for its line.
                const bool feed=in.manual&&in.throttle>.35f&&fb<.45f&&!k.air&&k.off<.35f&&!outOfFuel;
                if(burnRoll<=0&&burnout>.16f&&feed&&av<5.5f){
                    burnRoll=DT;
                    // With the bars turned it leaves in a circle.
                    if(fabsf(in.steer)>.5f&&mode!=MODE_DRAG) circleWay=in.steer>0?1:-1;
                } else if(burnRoll>0){
                    burnRoll+=DT;
                    if(fabsf(in.steer)>.5f&&burnout>.35f&&av>2.f&&av<9.f&&burnRoll>.25f&&!circleWay&&mode!=MODE_DRAG) circleWay=in.steer>0?1:-1;
                }
                if(burnRoll>0&&feed){
                    const float hot=sstep(55.f,95.f,tireTemp);
                    burnout-=DT*(.20f+.026f*av+.16f*std::max(0.f,-shift)-.05f*hot+.25f*(1.f-in.throttle));
                    burnSpin=fmodf(burnSpin+(9.f+48.f*burnout)*DT,6.2831853f);
                    tireTemp=std::min(130.f,tireTemp+(6.f+18.f*burnout)*DT);
                    if(burnout<.07f){ regrip=std::max(regrip,.6f); burnRoll=burnout=0; }          // it has hooked up
                } else { burnout=std::max(0.f,burnout-DT*3.0f); if(burnout<=0) burnRoll=0; }
                burnArm=std::max(0.f,burnArm-DT*1.4f);
                // The engine has to have revved first: a mere touch of the lever does nothing.
                if(wasClutch&&!outOfFuel&&clutchRev>.14f&&fb<.1f&&rb<.1f&&(in.throttle>.30f||k.throttle>.30f)&&!k.air&&v>2.0f&&v<62.f){
                    // The plates bite and the spinning crankshaft throws its weight into the chain (see `flywheel` below). Upright, that lifts
                    // the front wheel. Leaned into a slow bend, it breaks the rear one loose.
                    if(fabsf(in.steer)>.5f&&carve*in.steer>.05f&&v<14.f&&mode!=MODE_DRAG) circleWay=in.steer>0?1:-1;
                    else { wheelieAsked=true; if(wheelie>0) wheelieVel=std::max(wheelieVel,.16f); }
                    clutchRev=0.f;
                }
            }
            clutchRev*=expf(-6.f*DT);
        }
        wasClutch=clutchHeld;
        // Normal tire temperature dynamics (warms with cornering/slides/braking, cools smoothly toward ambient)
        if(!burningNow){
            const float ambT=30.f-5.f*roadWet;
            const float heatLoad=std::max(rearSlide,powerSlide)*18.f+fabsf(carve)*av*.08f+(fb+rb)*av*.04f;
            const float coolRate=(1.4f+.9f*roadWet)*std::max(0.f,tireTemp-ambT)/55.f;
            tireTemp=std::clamp(tireTemp+(heatLoad-coolRate)*DT,22.f,130.f);
        }
    }

    if(i==0){
        // Slow riding on purpose. Each figure has its own controls, so none of them comes by itself.
        const bool road=in.manual&&!k.air&&k.off<.15f&&!k.done&&mode!=MODE_DRAG;
        const float gas=outOfFuel||clutchHeld?0.f:in.throttle;
        auto ramp=[](float& x,float to,float up,float down){ x+=std::clamp(to-x,-(to*x<0||fabsf(to)<fabsf(x)?down:up)*DT,(to*x<0||fabsf(to)<fabsf(x)?down:up)*DT); };
        const bool slowly=road&&wheelieAsked&&wheelie>.10f&&gas>.25f&&rb>.4f&&fb<.2f&&av<25.f;
        ramp(slowLift,slowly?1.f:0.f,3.5f,1.6f);
        const bool over=shift>.45f;          // his weight over the front wheel
        const bool nose=road&&(clutchHeld||over)&&fb>.35f&&rb<.3f&&in.throttle<.15f&&wheelie<.02f&&av<(over?27.f:19.f)&&v>(stoppie>.05f?.7f:3.5f)&&fabsf(carve)<.40f;
        ramp(noseLift,nose?1.f:0.f,2.5f,1.4f);
        // Leaning back on the gas asks for a wheelie as much as the clutch does; whether the wheel comes up is for weight and torque to decide.
        const bool back=road&&shift<-.35f&&in.weight<-.3f;
        if(back&&gas>.5f&&fb<.1f&&rb<.1f&&v>2.f&&fabsf(carve)<.16f&&circle==0) wheelieAsked=true;
        ramp(hang,back&&wheelieAsked&&wheelie>.05f?1.f:0.f,2.6f,1.8f);
        if(!road||gas<.35f||fb>.3f||wheelie>.35f||av>15.5f||v<1.f) circleWay=0;
        else if(circleWay){
            if(fabsf(in.steer)>.25f){ circleWay=in.steer>0?1:-1; circleT=.30f; }     // the other way without stopping: a figure of eight
            else if((circleT-=DT)<=0) circleWay=0;
        }
        ramp(circle,float(circleWay),2.4f,2.8f);
        const float turn=burningNow?in.steer*2.5f*sstep(.10f,.55f,burnout):0.f;
        spin=mix(spin,turn,ease(fabsf(turn)>fabsf(spin)?3.5f:8.f)); if(!burningNow&&fabsf(spin)<.03f) spin=0;
    }

    const int nosStage=i==0?playerTune.level[UP_NOS]:setup?setup->nos:0;
    const float nosDur=NITRO_T+nosStage*.35f;
    const float nosPush=(i==0?8.8f:8.5f)+nosStage*1.35f;
    if(i==0&&in.manual&&fuelEnabled&&!k.done&&clock>=0){
        const float bmFuel=(playerTune.boostMap==0)?.82f:(playerTune.boostMap==2?1.24f:1.f);
        const float burnRate=.00038f+.0033f*in.throttle*(.45f+.55f*k.rpm)*bmFuel+(k.nitro>.1f?.0042f:0.f)+burnout*.0028f;
        fuel=std::max(0.f,fuel-burnRate*box.consumption*DT);
        lowFuel=(fuel<.18f);
        outOfFuel=(fuel<=.0001f);
        if(outOfFuel) k.nitro=0.f;
    } else if(i==0&&!fuelEnabled){
        lowFuel=false; outOfFuel=false;
    }
    if(in.nitro&&fb<=.5f&&k.tanks>0&&k.nitro<=.15f&&!k.done&&!(i==0&&outOfFuel)){ k.tanks--; k.nitro=nosDur;
        if(i>0) mind[i].boostReady=clock+nosDur+1.6f;
        events.push_back({BOOST,i,.75f}); }
    if(fb>.5f) k.nitro=0;
    const float kick=std::min(1.f,k.nitro*4)*(1-sstep(top*1.12f,top*1.34f,av));
    k.throttle=mix(k.throttle,in.throttle,ease(in.throttle>k.throttle?motor.open:motor.close));
    // Let the launch clutch slip in first, then lock crank speed to the wheel.
    const float launch=k.gear==1?lerpf(idle,motor.launch,k.throttle):idle;
    const float coupled=std::clamp(i==0?lerpf(r,.46f+.34f*in.throttle,fabsf(circle)):r,launch,1.03f);
    float flywheel=0;          // extra push while the clutch brings crankshaft and wheel together (m/s2)
    if(!clutchHeld&&!burningNow){
        const float bite=i==0?1.f-plates:1.f;
        const float rate=shiftLock>0?3.f/box.shiftTime:lerpf(1.5f,32.f,bite*bite*bite);
        if(i==0&&plates>0&&gasHand>.2f) flywheel=(130.f+70.f*std::clamp(frame.back/frame.high-1.1f,0.f,.3f)/.3f)*motor.lift*bite*std::max(0.f,std::min(k.rpm,1.f)-std::min(coupled,.85f));
        const float spun=burnRoll>0?std::max(coupled,(.42f+.50f*burnout)*k.throttle+.08f):coupled;          // over a spinning tyre the engine sings on
        k.rpm=mix(std::max(idle,k.rpm),spun,ease(burnRoll>0?12.f:rate));
    }
    const float combinedBrk=std::clamp(fb+rb*.55f,0.f,1.f);
    k.brake=mix(k.brake,combinedBrk,ease(in.manual?22:10));
    const float dir=v>=0?1:-1;
    const float dragBonus=(i==0&&shiftBoost>0)?(shiftQuality==2?4.8f:1.8f):0.f;
    // Partial mechanical advantage for short gears, retaining the power
    // ceiling at speed and the final drive multiplier already in B.pull.
    const float leverage=.68f+.40f*gear[1]/gear[k.gear];
    // Rear traction caps the big twin in first without dulling roll-ons.
    const float torque=std::min(1.16f,motor.pullAt(coupled)*leverage);
    const float revCut=i==0&&shiftLock>0?0.f:overRev?.08f:1.f;
    const float driveEngage=i==0?1.f-plates:1.f;
    // Warm rear tire (+8% traction around 85-105 C) & Anti-Lag instant turbo reprise (+10% brief surge!)
    const float warmGrip=(i==0)?(1.f+.08f*sstep(45.f,88.f,tireTemp)-.04f*sstep(114.f,130.f,tireTemp)):1.f;
    const float alsPunch=(i==0&&alsBoost>0.f&&in.throttle>.4f)?1.10f:1.f;
    // The turbo pushes once it has pressure: a short wait, then all at once. Anti-lag keeps it turning with the throttle shut.
    if(i==0){
        const int stage=outOfFuel?0:playerTune.level[UP_TURBO];
        spool=spoolStep(spool,stage,coupled,clutchHeld?0.f:k.throttle,DT);
        if(stage&&alsBoost>0.f) spool=std::max(spool,.72f);
    }
    const float forced=i==0?B.blown*spool:0.f;
    float push=(k.throttle*revCut*warmGrip*alsPunch*std::min(B.pull*torque*(1+forced),boost*B.power*(1+.75f*forced)/std::max(av,8.f))+(nosPush*kick)+dragBonus)*driveEngage*(1-.45f*soft);
    if(i==0&&burnRoll>0) push=std::min(push,lerpf(push,.56f*G*(1.f-.35f*wetLoss),sstep(.03f,.22f,burnout)));          // rubber that slides pushes less than rubber that grips
    // At the limiter the engine only holds the speed: the push fades into the drag.
    if(i==0&&B.most>0&&k.nitro<=0) push=std::min(push,lerpf(push,B.drag*v*v+.25f,sstep(B.most-1.5f,B.most,av)))*(av>B.most?0.f:1.f);
    if(i==0&&outOfFuel){
        // Tank dry: bike sputters in limp mode (~47 km/h) until you reach a gas station or press R for roadside tow!
        if(av>13.0f) push=0.f;
        else push*=.38f;
    }
    if(burningNow||burnStage){
        // Locked front brake holds the bike in place (slight rolling creep only if front brake is feathered 0.45..0.68)
        push*=(fb>.70f?0.f:std::clamp((.70f-fb)*2.8f,0.f,.22f));
    }
    // Separated Front Brake (strong ~78% stopping power; +18% bite during controlled Stoppie) + Rear Brake (~40%, stabilizes corners & balances wheelies)
    const float stoppieBite=(i==0&&in.manual)?(1.f+.18f*sstep(.06f,.28f,stoppie)):1.f;
    const float wetBrk=1.f-.20f*wetLoss;
    // A wheel in the air brakes nothing. With his weight back the rear tyre holds more and the bike stops a little shorter.
    const float frontStop=i==0&&in.manual?frontBrakeNow*.78f*stoppieBite*B.brake*ARC.brake*wetBrk*(1.f-.65f*sstep(.02f,.10f,wheelie))*(1.f+.05f*std::max(0.f,-shift)):0.f;
    const float rearStop=i==0&&in.manual?rearBrakeNow*.40f*B.brake*ARC.brake*wetBrk*(1.f-.90f*sstep(.02f,.10f,stoppie))*(1.f-.16f*shift):0.f;
    const float brkDecel=i==0&&in.manual?frontStop+rearStop:(in.manual?(frontBrakeNow*.78f+rearBrakeNow*.40f)*ARC.brake:k.brake)*B.brake*wetBrk;
    float hold_=brkDecel*(1-.5f*soft)+B.drag*(1-.35f*kick)*v*v+.25f+(1-k.throttle)*(1-kick)*(in.manual?ARC.coast*box.engineBrake*(.45f+.90f*std::min(r,1.f))*leverage*driveEngage:.9f)*std::min(1.f,av/6)+(in.manual?ARC.scrub*sstep(.25f,1.f,fabsf(k.steer))*sstep(14,42,av):0.f)+soft*(.20f*av+.5f)*(in.manual?.8f:1.f);
    if(burnStage||(burningNow&&fb>.70f)){ k.stuck=0; k.speed*=expf(-14.f*DT); }
    else if(in.manual&&!clutchHeld&&(fb>.5f||rb>.5f)&&in.throttle<.1f&&v<.35f&&(i||stoppie<=0)){ k.stuck+=DT; if(k.stuck>.22f||v<-.05f) k.speed=std::max(-4.2f,v-3.0f*DT); else k.speed=std::max(0.f,v-6*DT); k.brake=mix(k.brake,0,ease(30)); }
    else { if(in.manual) k.stuck=0; float acc=push-sinf(k.grade)*G*(av>.5f||push>0?1.f:0.f)-dir*hold_; float nv=v+acc*DT; if(push<=.01f&&nv*v<=0) nv=0; k.speed=in.manual?nv:std::max(0.f,nv); if(in.manual&&v<0&&in.throttle>.1f) k.speed=std::min(k.speed+6*DT,v+9*DT); }

    if(i==0&&in.manual){
        // On one wheel the rider trades gas against brake: the speed settles instead of running away.
        auto settle=[&](float want,float slower,float faster,float much){ k.speed=mix(k.speed,v+std::clamp((want-v)*1.3f,-slower,faster)*DT,much); };
        if(slowLift>0) settle(lerpf(3.6f,5.6f,in.throttle),4.2f,2.5f,slowLift);
        if(circle!=0) settle(lerpf(4.6f,6.4f,in.throttle),5.5f,5.f,fabsf(circle));
        // The higher the rear stands, the less braking it takes to keep it there: near the balance point the bike rolls on and on.
        if(noseLift>0) k.speed=mix(k.speed,std::max(0.f,v-std::clamp(Balance::carries(poise.front,poise.high,stoppie),1.5f,3.2f)*(.55f+.45f*fb)*DT),noseLift*sstep(.02f,.10f,stoppie));
    }

    float correction=0.f;
    // Wheelie, Stoppie & Pops-and-Bangs / Anti-Lag dynamics for player
    if(i==0&&in.manual){
        wallScrapeT=std::max(0.f,wallScrapeT-DT);
        popTimer=std::max(0.f,popTimer-DT);
        // Only another exhaust spits fire: every kit bangs in its own rhythm (exhaust.h). 0 = quiet, 1 = Pops & Bangs, 2 = Anti-Lag, which needs a turbo
        const int pipe=std::clamp(playerTune.level[UP_EXHAUST],0,3);
        const int exMode=playerTune.exhaustMode==2&&playerTune.level[UP_TURBO]<=0?1:std::clamp(playerTune.exhaustMode,0,EXHAUST_MODE_COUNT-1);
        if(pipe>0){
            const ExhaustKit& kit=exhaustKit(bikeList()[k.bike].model);
            const float size=.50f+.20f*pipe+.10f*(exMode==2);          // .7, .9 and 1.1 by stage
            auto bang=[&](float p){ events.push_back({BACKFIRE,0,p}); popFlash=std::max(popFlash,std::min(1.35f,1.25f*p)); if(exMode==2) alsBoost=.55f; };
            auto burst=[&](int shots,float p){ bang(p); shotsLeft=shots-1; shotWait=kit.gap; shotPower=p; popTimer=.16f+kit.gap*shots; };
            const bool up=k.gear>prevGear, gearPop=k.gear!=prevGear&&av>10.f&&k.rpm>(exMode==0?.74f:.40f);
            const bool decelPop=exMode>=1&&prevThrottle>.52f&&in.throttle<.20f&&k.rpm>(exMode==2?.38f:.46f)&&av>9.f;
            if(shotsLeft>0&&(shotWait-=DT)<=0.f){
                --shotsLeft; shotWait=kit.gap*(.85f+.3f*rnd()); bang(shotPower*(.62f+.38f*rnd()));
            }
            if((gearPop||decelPop)&&popTimer<=0.f) burst(up?1+(pipe==3&&kit.shots>1):decelPop?kit.shots+(exMode==2):1,size*(.70f+.30f*k.rpm));
            else if(exMode>=1&&in.throttle<.18f&&k.rpm>(exMode==2?.40f:.50f)&&av>12.f&&popTimer<=0.f&&shotsLeft<=0&&rnd()<DT*kit.chatter*(.45f+.25f*pipe)*(exMode==2?1.9f:1.f)){
                bang(size*(.45f+.40f*rnd())*(.70f+.30f*k.rpm)); popTimer=(.06f+.16f*rnd())/(.6f+.13f*kit.chatter);
            } else if(pipe>=2&&k.rpm>=1.f&&in.throttle>.8f&&popTimer<=0.f){ bang(size*(.55f+.25f*rnd())); popTimer=.11f+.05f*rnd(); }          // against the limiter
        } else shotsLeft=0;
        const float snap=in.throttle-prevThrottle; popRest=std::max(0.f,popRest-DT);
        prevThrottle=mix(prevThrottle,in.throttle,ease(10.f));
        prevGear=k.gear;

        // The bike turns about the wheel that stays down: the push of the tyre works on the height of the centre of gravity, the weight on its
        // distance from that wheel (chassis.h). The rider does the rest: he opens and shuts the gas, or the brake, to keep it where he wants it.
        constexpr float EASY=.82f;          // everything a little slower than real, so that there is time to answer
        const float thrown=std::max(0.f,-(110.f*(std::clamp(in.weight,-1.f,1.f)-shift)-19.f*shiftVel));          // pulling himself back he pulls at the bars
        const float drive=push+flywheel;
        if(k.air||v<1.5f){ wheelieAsked=false; wheelie=mix(wheelie,0.f,ease(10)); wheelieVel=0; wheelieHoldT=0; }
        else {
            const float aero=std::clamp(1.14f-av/78.f,.30f,1.f);          // the faster, the more the wind holds the front down
            const float soft_=1.f-.06f*std::clamp(playerTune.suspStiff,-1.f,1.f);
            const float back=std::max(0.f,-shift), over=std::max(0.f,shift);
            const float arms=.030f*thrown+.95f*back*back;          // the jerk when he throws himself back, then his arms on the bars
            const bool idleUp=wheelie<=0&&wheelieVel<=0;
            if(idleUp&&circle==0&&!outOfFuel&&fb<.1f&&rb<.1f&&in.throttle>.88f&&!clutchHeld&&v>4.f&&v<24.f&&(k.gear==1||k.nitro>.2f)&&!wheelieAsked&&shift<.3f&&poise.lift(0,push)>-2.4f){
                wheelieVel=(k.nitro>.2f?.62f:.34f)*(1.f-.16f*playerTune.swingarm);          // the front gets light on a hard pull
                if(B.pop>0&&popRest<=0) popRest=6.f;
            }
            // A light bike with long legs: snapping the throttle open is enough, upright and in the first three gears,
            // now and then. Otherwise it pulls like the others, so that riding hard is not one long wheelie.
            if(B.pop>0&&popRest<=0&&wheelie<=.02f&&wheelieVel<.3f&&!outOfFuel&&fb<.1f&&rb<.1f&&!clutchHeld&&snap>.45f&&v>5.f&&v<34.f&&k.gear<=3&&fabsf(carve)<.12f&&circle==0&&shift<.3f){
                wheelieVel=B.pop*1.15f*(1.f-.16f*playerTune.swingarm); popRest=6.f;
            }
            if(idleUp&&wheelieAsked&&over<.3f&&poise.lift(0,drive*aero)*soft_+arms>0.f) wheelieVel=.16f;
            if(wheelie<=0&&wheelieVel<=0&&plates<=0&&!(shift<-.35f&&gasHand>.5f)) wheelieAsked=false;
            if(wheelie>0||wheelieVel>0){
                // How high the drive alone may carry the wheel: a hand over the road, a good deal more on a short light bike in its low gears, for a moment.
                const float reach=B.pop>0&&k.gear<=3?lerpf(.10f,.29f,sstep(2.6f,4.4f,popRest)):.11f+.03f*(k.nitro>.1f);
                const float stands=Balance::stands(poise.back,poise.high);
                // Where he holds it (the big tourer lower, its cases would scrape): high on the gas, near the balance point when he hangs off the back, down again when he goes forward.
                const float want=std::max(.06f,lerpf(.16f,frame.mass>350?.45f:.56f,sstep(.15f,1.f,gasHand))+back*std::clamp(stands-.50f,.08f,frame.mass>300?.08f:.26f)-.42f*over);
                const float feather=1.f-sstep(want-.18f,want+.05f,wheelie+.20f*wheelieVel);
                float wAcc=EASY*soft_*poise.lift(wheelie,drive*aero*feather);
                wAcc+=EASY*arms*(gasHand>.3f?1.f:.3f)*(1.f-sstep(.2f,.6f,wheelie));
                // past it he shuts the gas and touches the pedal
                wAcc-=sstep(want,want+.10f,wheelie)*(5.f*(wheelie-want)+1.5f+4.5f*std::max(0.f,wheelieVel));
                wAcc-=rearBrakeNow*(5.6f+2.f*wheelie)*(1.f-slowLift)+frontBrakeNow*5.f;
                wAcc-=.15f*sstep(.30f,.80f,fabsf(k.steer));          // turning the bars helps it down again
                wAcc-=9.f*fabsf(circle);          // a tyre that slides has no grip left to lift with
                if(slowLift>0){
                    // The gas carries the bike up to where it stands by itself, the brake pedal keeps it from going over.
                    const float hold=lerpf(.58f,.84f,sstep(.25f,1.f,in.throttle))+.05f*back-.16f*over+.022f*sinf(t*2.1f)+.012f*sinf(t*5.3f);
                    wAcc=mix(wAcc,(hold-wheelie)*16.f-2.6f*wheelieVel,slowLift);
                }
                if(!wheelieAsked) wAcc=std::min(wAcc,(reach-wheelie)*30.f-7.f*wheelieVel);
                wheelieVel=(wheelieVel+wAcc*DT)*expf(-1.1f*DT);
                wheelie+=wheelieVel*DT;
                if(wheelie<=0.f){
                    if(wheelieVel<-.45f){          // the fork takes the blow
                        forkVel+=std::min(1.5f,-wheelieVel*.72f); k.shake=std::min(1.f,k.shake-.10f*wheelieVel);
                        events.push_back({LAND,0,std::min(.65f,-wheelieVel*.25f)});
                    }
                    wheelie=wheelieVel=0;
                }
                const float roof=lerpf(frontLift.limit,slowZone.limit,std::max(slowLift,hang));
                if(wheelie>roof){ if(wheelie-roof<.02f) wheelie=roof; else wheelie=std::max(roof,wheelie-.9f*DT); wheelieVel=std::min(wheelieVel,0.f); }
                if(wheelie>.14f&&!highLift()){
                    wheelieHoldT+=DT;
                    // Wheelie grants slight straight-line slipstream/NOS bonus as in GDD!
                    if(av>12.f&&av<65.f&&in.throttle>.7f&&!outOfFuel&&!clutchHeld) k.speed+=0.55f*DT;
                } else wheelieHoldT=0;
            } else { wheelieHoldT=0; }
        }
        // On the front wheel: braking throws the weight on the fork first, and only once that is down can the rear come up.
        const float sunk=std::clamp(fork/(.70f*frame.forkDown),0.f,1.f);
        if(k.air||wheelie>.02f||k.off>.18f||(noseLift<=0&&(v<4.5f||fabsf(carve)>.30f))){
            forkLoad=mix(forkLoad,0.f,ease(14.f));
            if(stoppie>.001f){
                stoppieVel=(stoppieVel+std::min(EASY*poise.nose(stoppie,0),-2.4f)*DT)*expf(-1.1f*DT);          // he sits back: past the balance point too the rear comes down
                stoppie+=stoppieVel*DT;
                if(stoppie<=0.f){ if(stoppieVel<-.45f){ shockVel+=std::min(1.3f,-stoppieVel*.62f); k.shake=std::min(1.f,k.shake+.14f); } stoppie=0.f; stoppieVel=0.f; }
            } else { stoppie=0.f; stoppieVel=0.f; }
        } else {
            forkLoad=mix(forkLoad,sunk*sstep(.35f,.90f,frontBrakeNow),ease(20.f));
            const float over=std::max(0.f,shift), back=std::max(0.f,-shift);
            const float wetGrip=1.f-.54f*wetLoss, upright=1.f-sstep(.10f,.26f,fabsf(carve));
            const float noRear=1.f-sstep(.14f,.42f,rearBrakeNow), noGas=1.f-sstep(.08f,.28f,in.throttle);
            const float spdWin=sstep(5.5f,12.f,av)*(1.f-.30f*sstep(42.f,68.f,av));
            const float grip=sstep(.45f,.85f,forkLoad)*wetGrip*upright*noRear*noGas*(1.f-.06f*playerTune.suspStiff);
            if(stoppie>0||stoppieVel>0||noseLift>0||poise.nose(0,1.10f*frontStop*spdWin*grip)>0){
                // His fingers ease the lever before it goes too far. Over the front wheel he lets it come higher.
                const float want=lerpf(.24f,.52f,over)*(1.f-.5f*back)*sstep(.55f,.95f,frontBrakeNow);
                const float feather=1.f-sstep(want-.12f,want+.04f,stoppie+.16f*stoppieVel);
                float sAcc=EASY*poise.nose(stoppie,1.10f*frontStop*spdWin*grip*feather);
                sAcc-=sstep(want,want+.08f,stoppie)*(1.5f+5.f*std::max(0.f,stoppieVel));
                if(noseLift>0){
                    // Long and heavy bikes come up less. He works the lever against his own weight, and the bike rolls on its front wheel.
                    const float light=std::clamp(1.f-.50f*(frame.base-frame.back-1.13f*frame.high),.62f,1.f);
                    const float hold=lerpf(.44f,.70f,sstep(.35f,1.f,fb))*light*(1.f-.35f*wetLoss)+.018f*sinf(t*2.4f)+.010f*sinf(t*5.7f);
                    sAcc=mix(sAcc,sstep(.12f,.45f,sunk+stoppie*4.f)*(hold-stoppie)*12.f-3.0f*stoppieVel,noseLift);
                }
                stoppieVel=(stoppieVel+sAcc*DT)*expf(-1.4f*DT);
                stoppie+=stoppieVel*DT;
                if(stoppie<=0.f){
                    if(stoppieVel<-.45f){
                        shockVel+=std::min(1.3f,-stoppieVel*.62f); k.shake=std::min(1.f,k.shake+.14f);
                        events.push_back({LAND,0,std::min(.55f,-stoppieVel*.28f)});
                    }
                    stoppie=0.f; stoppieVel=0.f;
                }
                const float roof=lerpf(rearLift.limit,noseZone.limit,std::max(noseLift,over));
                if(stoppie>roof){ if(stoppie-roof<.02f) stoppie=roof; else stoppie=std::max(roof,stoppie-.9f*DT); stoppieVel=std::min(stoppieVel,0.f); }
            }
        }
        // What each tyre carries now, and how far the springs sink under it.
        {
            const float still=poise.back+poise.front, acc=push-(frontStop+rearStop)*std::min(1.f,av/1.5f), corner=1.f/std::max(.6f,cosf(std::clamp(k.lean,-.9f,.9f)));
            const Balance rest(frame,0,.08f*std::clamp(playerTune.swingarm,0,2));
            const float f0=rest.back/still, r0=rest.front/still;
            float onFront=(poise.back-acc/G*poise.high)/still, onRear;
            if(k.air) onFront=onRear=0; else if(wheelie>.005f){ onFront=0; onRear=1; } else if(stoppie>.005f){ onFront=1; onRear=0; }
            else { onFront=std::clamp(onFront,0.f,1.f); onRear=1.f-onFront; }
            loadF=onFront/f0*corner; loadR=onRear/r0*corner;
            const float wF=6.2831853f*frame.forkHz, wR=6.2831853f*frame.shockHz, chain=push>0&&wheelie<=0?.72f:1.f;          // the chain pulls the tail up a little
            const float stiff=std::clamp(playerTune.suspStiff,-1.f,1.f);
            const float burning=burningNow||burnStage?1.f:0.f;
            const bool hitF=spring(fork,forkVel,G/(wF*wF)*(loadF-1.f)+.030f*burning*frontBrakeNow,frame.forkHz,frame.forkUp,frame.forkDown,stiff);
            const bool hitR=spring(shock,shockVel,G/(wR*wR)*(loadR-1.f)*chain+.022f*burnout,frame.shockHz,frame.shockUp,frame.shockDown,stiff);
            if(hitF||hitR) k.shake=std::min(1.f,k.shake+.12f);
        }
        // Balance is earned by holding a steady pitch, not by passing
        // through a target angle once during lift or touchdown.
        const bool frontUp=wheelie>.14f;
        const bool rearUp=stoppie>.08f;
        const bool stunt=(frontUp||rearUp)&&!k.air&&!k.done&&clock>0&&k.off<.15f&&v>(slowLift>.5f||noseLift>.5f?1.5f:5.f);
        const bool steady=frontUp?frontZone().steady(wheelie,wheelieVel):rearZone().steady(stoppie,stoppieVel);
        balanceTime=stunt&&steady?std::min(60.f,balanceTime+DT):0.f;
        if(stunt&&!highLift()){
            const float factor=balanced()?1.5f:1.f;
            const float gain=(frontUp?8.5f:7.5f)*(playerCrew==CREW_APEX?1.15f:1.f);
            nosCharge=std::min(100.f,nosCharge+gain*factor*DT);
            styleScore+=42.f*factor*DT;
        } else if(clock>0&&!k.done&&(fabsf(circle)>.45f||fabsf(spin)>.6f)){
            nosCharge=std::min(100.f,nosCharge+5.5f*DT);
            styleScore+=38.f*DT;
        }
        // Opposite lock on an established slide lets the rider unwind the
        // line while carrying slip. Full stick always requests a direction
        // change. On keys, hold the rear brake to feather opposite lock.
        const float side=std::copysign(1.f,driftAngle);
        const float opposing=-in.steer*side;
        const float lock=!in.stick&&rb>.5f&&opposing>.9f?.38f:opposing;
        const float edge=onStage?H:isCity?(cityGrid().onFastRoad(k.x,k.z,k.y)?1.f:-cityGrid().distFromAsphalt(k.x,k.z)):H-a;
        const bool onRoad=!k.air&&v>7.f&&edge>=0&&!k.done&&clock>0&&wallScrapeT<=0&&circle==0;
        if(onRoad&&mode!=MODE_DRAG&&wheelie<.08f&&stoppie<.04f&&fb<.4f){
            // It takes more slip to initiate a drift than to sustain it.
            const float slip=sstep(.045f,counterTime>0?.068f:.12f,fabsf(driftAngle))*sstep(.04f,.13f,side*carve)*(1.f-sstep(.01f,.03f,creep));
            const float balance=sstep(.08f,.28f,lock)*(1.f-sstep(.55f,.84f,lock));
            const float drive=outOfFuel?0.f:in.throttle*driveEngage;
            correction=slip*balance*std::max(sstep(.25f,.55f,drive),sstep(.4f,.8f,rb));
        }
        // Controllable Corner-Exit Power-Slide (accelerating hard/early while leaned in a bend) + Rear-Brake Slide ("backing it in")
        // Self-stabilizing & easy to control: tail steps out naturally up to ~16 deg without ever causing unfair falls!
        if(k.air||av<4.5f){
            rearSlide=mix(rearSlide,0.f,ease(14));
            powerSlide=mix(powerSlide,0.f,ease(14));
        } else {
            const float turnAmt=std::max(fabsf(carve), fabsf(k.steer)*.42f);
            // 1. The pedal locks the rear wheel: the easier the less weight it carries, so leaning forward or braking in front as well helps it out.
            const float lightRear=std::clamp(1.18f-.18f*loadR,.90f,1.22f)*(1.f+.14f*shift);
            const float rbLevel=std::min(1.f,sstep(.42f,.92f,rearBrakeNow)*lightRear)*sstep(4.5f,10.f,av)*(1.f-.35f*k.off);
            const float wantRear=rbLevel*(.48f+.52f*sstep(.06f,.24f,turnAmt))*(1.f-slowLift);
            // Let go, the tyre does not grip again at once. With the gas open it goes straight from locked to spinning, and the slide lives on for a moment.
            if(rearSlide>.30f&&wantRear<rearSlide-.02f) regrip=std::max(regrip,std::min(1.f,rearSlide*1.25f)*sstep(.02f,.12f,fabsf(driftAngle)));
            else regrip=std::max(0.f,regrip-DT/1.05f);
            skidT=wantRear>.5f&&turnAmt>.10f?std::min(1.f,skidT+DT/.8f):std::max(0.f,skidT-DT*3.f);
            rearSlide=mix(rearSlide,wantRear,ease(wantRear>rearSlide?9.f:7.f));

            // 2. Corner-exit power-slide: opening throttle early/hard while leaned over breaks rear traction slightly
            const float gearTrq=k.gear<=2?1.16f:k.gear==3?.96f:k.gear==4?.74f:.48f;
            const float tireGrip=(mode==MODE_DRIFT?1.f-.025f*playerTune.level[UP_TIRES]:1.f-.07f*playerTune.level[UP_TIRES]);
            const float surfaceSlip=1.f+.30f*roadWet+.35f*k.off;
            // Measure lean load relative to the tire's lateral capacity so stickier
            // upgrades do not inflate rear wheelspin or award free Drift points.
            const float stockLean=atanf(tanf(bikeList()[k.bike].lean)/SHARP);
            const float tunedLean=atanf(tanf(B.lean)/SHARP);
            const float leanLoad=sstep(.13f,.36f,fabsf(carve)*(stockLean/std::max(tunedLean,.01f)));
            const float gas=outOfFuel?0.f:in.throttle*driveEngage;
            const float gasLoad=std::max(sstep(.58f,.95f,gas),correction*.82f*sstep(.25f,.68f,gas));
            const float speedWin=sstep(6.5f,14.5f,av)*(1.f-.32f*sstep(56.f,82.f,av));
            const float nosKick=(k.nitro>.1f)?1.35f:1.f;
            // Outside the drift contests the rear tyre hooks up: a key is either
            // flat out or shut, so gas in a bend cannot by itself mean "slide".
            // Only a deep lean in the low gears lets it move a few degrees; the
            // rear brake still starts a real slide and opposite lock carries it.
            const float hooked=mode==MODE_DRIFT?1.f:
                lerpf(.12f,.42f,sstep(.28f,.44f,fabsf(carve))*(1.f-sstep(18.f,34.f,av)))*(1.f+.5f*wetLoss);
            const float wantPower=std::clamp(std::max({leanLoad*hooked*(1.f+.35f*shift),.82f*correction,.95f*regrip*sstep(.04f,.14f,std::max(turnAmt,fabsf(driftAngle)))})*gasLoad*speedWin*gearTrq*tireGrip*surfaceSlip*nosKick*(1.f-rearBrakeNow),0.f,1.f);
            powerSlide=mix(powerSlide,wantPower,ease(wantPower>powerSlide?8.5f:11.5f));
            if(powerSlide>.08f&&circle==0) k.rpm=std::min(1.03f,k.rpm+.055f*powerSlide);
        }
        powerSlide=std::max(powerSlide,.85f*fabsf(circle));
        if(circle!=0) burnSpin=fmodf(burnSpin+(8.f+22.f*in.throttle)*fabsf(circle)*DT,6.2831853f);
        // Style and NOS require a genuine, grounded turn. A locked tire
        // in a straight line or on the shoulder only produces wheel slip.
        const float slide=std::max(powerSlide,rearSlide);
        const bool turning=fabsf(carve)>.065f&&fabsf(driftAngle)>.035f&&carve*driftAngle>0&&creep<.02f;
        const bool scoring=onRoad&&turning&&slide>.13f&&wheelie<.08f&&stoppie<.04f;
        counterTime=scoring&&correction>.45f?std::min(1.f,counterTime+DT):0.f;
        driftWallBonus=false;
        if(!k.done&&clock>0&&mode!=MODE_STUNT){
            if(scoring){
                nosCharge=std::min(100.f,nosCharge+6.5f*powerSlide*DT*(playerCrew==CREW_APEX?1.15f:1.f));
                styleScore+=(38.f*powerSlide+26.f*rearSlide)*DT;
                driftWallBonus=edge<2.35f;
                const float rate=(fabsf(driftAngle)*57.2958f*1.35f+slide*18.f)*v;
                driftChain+=rate*(driftWallBonus?1.5f:1.f)*(controlledDrift()?1.25f:1.f)*DT;
                driftMul=std::min(5.f,1.f+driftChain/1800.f);
                driftHoldT=driftWindow;
            } else if(driftChain>0.f && (driftHoldT-=DT)<=0.f){
                bankDrift();
            }
        }
    }

    float hold=1-.55f*std::min(1.f,k.wob);
    const float initialSlip=i==0&&in.manual?driftAngle:0.f;
    float moveYaw=k.yaw;
    if(in.manual){
        const Feel& f=FEEL;
        // Steering toward the outside progressively opens the radius.
        // Leave the bike leaned into the bend while the rear is sliding.
        const float arc=std::copysign(.76f-.42f*(in.stick?fabsf(in.steer):.38f),driftAngle);
        const float want=mix(in.steer,arc,correction)*hold;
        const bool reversing=want*k.steer<0;
        const bool releasing=fabsf(want)<fabsf(k.steer);
        const float fast=sstep(25.f,55.f,av);
        // Keep small corrections precise on the motorway. A committed turn
        // still reaches the same steering lock and lean on each bike.
        const float curve=f.curve+(in.stick?.23f*fast:0.f);
        const float attack=f.up*(1.f+.24f*sstep(.25f,.9f,fabsf(want))*(1.f-.5f*fast));
        const float rate=(reversing?f.flip:releasing?f.back:attack)*B.agile*(in.stick?1.7f:1.f);
        k.steer+=std::clamp(want-k.steer,-rate*DT,rate*DT);
        const float c=k.steer*(1-curve+curve*fabsf(k.steer));
        // Rear brake slide tightens corner turn-in cleanly; early hard power-slide slightly widens line; heavy front brake resists turn-in
        const float slideTurn=1.f+.17f*rearSlide-.07f*powerSlide-.12f*frontBrakeNow*sstep(.15f,.45f,fabsf(carve));
        const float wheelieTurn=1.f-.48f*sstep(.12f,.45f,wheelie);
        const float wetLat=1.f-.18f*wetLoss;
        const float grip=G*tanf(B.lean)*wetLat*(1-.40f*soft)*slideTurn;
        const float lateral=std::min(av*av/f.tight,grip)*c*wheelieTurn;
        float lean=atanf(lateral/(G*SHARP))+(sinf(t*9.5f+i)*.085f+sinf(t*13)*.055f)*k.wob*std::min(1.f,av/12);
        const float walk=1.f-sstep(8.f,15.f,av);
        if(i==0&&slowLift>0) lean=mix(lean,c*.20f,slowLift*walk);
        if(i==0&&noseLift>0) lean=mix(lean,c*.12f,noseLift*walk);
        if(i==0) lean=mix(lean,std::copysign(.40f,circle),fabsf(circle));
        // Unload the old lean promptly through a chicane. Fade this help
        // to zero near upright, before rolling onto the opposite shoulder.
        const float unload=sstep(.01f,.14f,fabsf(carve))*
            (want*carve<0.f?1.f:1.f-sstep(.01f,.35f,fabsf(want)));
        const float roll=lerpf(f.roll0,f.roll1,sstep(12,60,av))*motor.roll*(.35f+.65f*B.agile)*(i==0?1.f+.10f*shift:1.f);          // weight on the front wheel turns in quicker
        const float drop=mix(carve,lean,ease(roll*(1.f+unload)));
        float rate_=v>=0?std::clamp(G*SHARP*bite(k.steer)*tanf(drop)/std::max(av,.6f),-av/2.4f,av/2.4f):-k.steer*av/2.6f;
        if(av<13.f&&v>.2f){
            const float lock=in.steer*sstep(0.f,.2f,fabsf(in.steer));
            rate_=std::clamp(rate_+lock*(open?.52f:.45f)*(1.f-av/13.f),-2.f,2.f);
        }
        if(i==0){
            // At low speed a tight turn takes more lean than the arcade line above asks for: show what such a bend needs on a real bike.
            const float need=std::clamp(std::clamp(atanf(rate_*av/G),-.72f,.72f)-drop,-.28f,.28f)*sstep(.45f,.90f,fabsf(k.steer))*sstep(2.f,4.5f,v)*(1.f-sstep(10.f,17.f,av))*(1.f-std::min(1.f,slowLift+noseLift));
            dip=mix(dip,(need*drop>0?need:0.f)+.10f*spin,ease(7.f));
            // One wheel in the air: the bike turns round the wheel that carries it.
            if(slowLift>0) rate_=mix(rate_,c*1.20f,slowLift*walk);
            if(noseLift>0) rate_=mix(rate_,c*1.75f*sstep(.20f,.50f,stoppie)*(1.f-sstep(4.f,11.f,av)),noseLift*walk);
            if(circle!=0) rate_=mix(rate_,std::copysign(lerpf(1.0f,1.75f,fabsf(in.steer)),circle),fabsf(circle));
        }
        k.lean=drop+(i==0?dip:0.f);
        // The front tire points closer to the direction of travel when
        // countersteering. Retain some rotation under power as grip returns.
        rate_*=1.f-.24f*correction;
        float dDrift=0.f;
        if(i==0){
            const float turnSign=(fabsf(drop)>.03f)?(drop>=0.f?1.f:-1.f):(k.steer>=0.f?1.f:-1.f);
            const float cornerFactor=sstep(.05f,.22f,std::max(fabsf(drop),fabsf(k.steer)*.48f));
            // A locked wheel in a bend swings out further the longer the pedal is held, most of all at town speed.
            float wantDrift=turnSign*(.22f*powerSlide+(.27f+.24f*skidT*(1.f-sstep(13.f,25.f,av)))*rearSlide*cornerFactor);
            wantDrift*=1.f-.22f*correction;
            // Fast, leaned over and on the gas, the rear tyre creeps out a few degrees. No smoke and no points: it is how the bike feels, not a drift.
            creep=.056f*(1.f+.14f*sinf(t*3.3f))*sstep(.16f,.42f,fabsf(drop))*sstep(.55f,.95f,k.throttle*driveEngage)*sstep(17.f,28.f,av)*(1.f-sstep(.05f,.15f,wheelie))*(1.f-.06f*playerTune.level[UP_TIRES]);
            if(!outOfFuel&&fabsf(wantDrift)<creep) wantDrift=turnSign*creep; else creep=0;
            // Straight-line heavy rear brake lock-up gives a mild, controllable rear tire wiggle
            if(rearSlide>.30f&&cornerFactor<.25f&&av>7.5f) wantDrift+=.045f*sinf(t*8.5f)*rearSlide;
            if(burnRoll>0&&circle==0) wantDrift+=burnout*(.21f*sinf(burnRoll*5.4f)*(1.f-.6f*fabsf(in.steer))+.30f*in.steer);          // the spinning tail wanders, and the bars send it out
            if(k.air||(av<3.5f&&burnRoll<=0)) wantDrift=0.f;
            wantDrift=std::clamp(wantDrift,-.50f,.50f);
            if(circle!=0) wantDrift=mix(wantDrift,std::copysign(.56f,circle),fabsf(circle));
            const float oldDrift=driftAngle;
            driftAngle=mix(driftAngle,wantDrift,ease(fabsf(wantDrift)>fabsf(driftAngle)?6.5f:lerpf(11.5f,3.2f,regrip)));
            dDrift=driftAngle-oldDrift;
        }
        // On the spot, and on the front wheel, the rear swings round the front contact patch.
        const float pivot=i==0?spin*DT+rate_*DT*noseLift*walk:0.f;
        if(pivot!=0){ k.x+=(sinf(k.yaw)-sinf(k.yaw+pivot))*.73f; k.z+=(cosf(k.yaw)-cosf(k.yaw+pivot))*.73f; }
        k.yaw=remainderf(k.yaw+rate_*DT+dDrift+(i==0?spin*DT:0.f),6.2831853f);
        moveYaw=(i==0)?remainderf(k.yaw-driftAngle,6.2831853f):k.yaw;
        // Gentle lane-assist in Drag so players focus on shifting & dodging cars cleanly
        if(mode==MODE_DRAG&&fabsf(in.steer)<.05f&&av>10){ const float dragTh=openDrag()?1.5707963f:th; k.yaw=remainderf(k.yaw+remainderf(dragTh-k.yaw,6.2831853f)*ease(2.2f),6.2831853f); moveYaw=k.yaw; }
    } else if(open){
        float up=fabsf(in.steer)>fabsf(k.steer)&&in.steer*k.steer>=0?4.5f:8.0f;
        k.steer+=std::clamp(in.steer*hold-k.steer,-up*DT,up*DT);
        float most=atanf(tanf(B.lean)*(1.f-.18f*wetLoss)/SHARP)*std::min(1.f,v/6.f)*(1-.30f*k.off);
        float want=std::clamp(k.steer*most*1.05f,-most,most);
        k.lean=mix(k.lean,want,ease(8));
        float rate=G*SHARP*tanf(k.lean)/std::max(v,4.5f);
        if(av<11.f&&v>0.2f) rate+=k.steer*1.15f*(1.f-av/11.f);
        k.yaw=remainderf(k.yaw+std::clamp(rate,-2.1f,2.1f)*DT,6.2831853f);
        moveYaw=k.yaw;
    } else {
        float up=fabsf(in.steer)>fabsf(k.steer)&&in.steer*k.steer>=0?3.4f:7.5f; k.steer+=std::clamp(in.steer*hold-k.steer,-up*DT,up*DT);
        float cv=T.val(T.curv,q.s+v*.10f), follow=cv*v*cosf(e)/std::max(.3f,1-cv*q.d), eMax=lerpf(.44f,.16f,sstep(8,60,v)), turn; bool road=a<H+2.5f&&fabsf(e)<1.1f;
        turn=road?follow*.70f+4.2f*(k.steer*eMax-e):k.steer*std::min(1.5f,11/std::max(v,1.f)); turn+=sinf(t*9.5f+i)*k.wob*.16f;
        float most=atanf(tanf(B.lean)*(1.f-.18f*wetLoss)/SHARP)*std::min(1.f,v/8)*(1-.35f*k.off), want=std::clamp(atanf(turn*v/(G*SHARP)),-most,most)+sinf(t*13+i*2)*k.wob*.07f*std::min(1.f,v/12); k.lean=mix(k.lean,want,ease(lerpf(8,5,sstep(10,60,v))));
        float slow_=std::max(0.f,1-v/8)*(v>.4f), rate=G*SHARP*tanf(k.lean)/std::max(v,5.f)*(1-slow_)+std::clamp(turn,-1.4f,1.4f)*slow_; k.yaw=remainderf(k.yaw+rate*DT,6.2831853f);
        moveYaw=k.yaw;
    }
    float2 rt=open?simd_make_float2(cosf(moveYaw),-sinf(moveYaw)):simd_make_float2(T.t[q.i].y,-T.t[q.i].x);
    k.x+=sinf(moveYaw)*k.speed*DT+rt.x*k.shove*DT; k.z+=cosf(moveYaw)*k.speed*DT+rt.y*k.shove*DT;
    k.lat=open?k.shove:(sinf(e-initialSlip)*k.speed+k.shove);
    if(i==0&&in.manual){
        // Both ends of the bike stand on their own spring; lifted, it turns about the wheel that is down.
        k.pitch=mix(k.pitch,stoppie-wheelie+(fork-shock)/frame.base,ease(30.f));
    } else {
        const float dive=k.brake*sstep(4.5f,15.f,av)*.052f, lift=k.throttle*std::min(1.f,18/std::max(av,9.f))*.055f;
        k.pitch=mix(k.pitch,dive-lift,ease(8.f));
    }
    k.shake=mix(k.shake,k.off*std::min(1.f,av/20)+.45f*std::min(1.f,k.wob)+.16f*std::max(rearSlide,powerSlide)+.38f*wallScrapeT+(i==0?.30f*burnout:0.f),ease(9));

    // NFSU2 Style NOS recharge for player: clean cornering + slipstream + speed + wheelies + stoppies
    if(i==0&&!k.done&&clock>0&&av>20.f&&k.off<.15f){
        const float crewMul=(playerCrew==CREW_APEX?1.15f:1.f)*(1.f+playerTune.level[UP_NOS]*.12f);
        float gain=0;
        if(fabsf(k.lean)>.24f&&av>25.f) gain+=6.5f*DT;
        if(av>48.f) gain+=3.2f*DT;
        // Queues and stationary police roadblocks cannot supply a slipstream.
        constexpr float minWakeSpeed=5.f; // 18 km/h
        bool drafting=false;
        auto inWake=[&](const auto& vehicle,float start,float end,float width){
            const auto delta=relativeToPlayer(vehicle);
            return delta.x>start&&delta.x<end&&fabsf(delta.y)<width&&cosf(vehicle.yaw-k.yaw)>.8f;
        };
        for(size_t j=1;j<b.size();j++) if(b[j].state==RIDING&&b[j].speed>=minWakeSpeed&&inWake(b[j],3.5f,28.f,1.9f)){ drafting=true; break; }
        if(!drafting) for(const auto& c:car) if(c.v>=minWakeSpeed&&inWake(c,5.f,26.f,2.1f)){ drafting=true; break; }
        if(drafting){ slipT=std::min(1.f,slipT+DT*2); gain+=11.f*DT; } else slipT=std::max(0.f,slipT-DT*2);
        if(gain>0){ nosCharge+=gain*crewMul; styleScore+=gain*8.f; }
    } else if(i==0) slipT=std::max(0.f,slipT-DT*2);
    if(i==0&&!k.done&&clock>0){
        const int capT=playerTune.maxTanks();
        if(nosCharge>=100.f){
            if(k.tanks<capT){ nosCharge-=100.f; k.tanks++; events.push_back({NOS_REFILL,0,float(k.tanks)}); }
            else nosCharge=100.f;
        }
    }

    // Forgiving arcade wall-scrape collisions (glancing hits spark, shake & bounce cleanly; only violent head-on impacts crash!)
    auto n=T.project(k.x,k.z,q.i);
    if(isCity){
        float2 bn; float pen;
        if(cityGrid().collide(k.x,k.z,k.y,.65f,bn,pen)){
            const float vx=sinf(k.yaw)*k.speed, vz=cosf(k.yaw)*k.speed;
            const float in_=std::max(0.f,-(vx*bn.x+vz*bn.y));
            const float headOnCos=av>1.f?in_/av:0.f;
            if(in_>(in.manual?ARC.rail*1.48f:13.f)&&(!in.manual||headOnCos>.68f)&&k.safe<=0&&!k.done){
                n=T.project(k.x,k.z,q.i); k.d=n.d; k.hint=n.i; count(i,n.s);
                events.push_back({HIT_RAIL,i,1});
                fall(i,-1,v3(bn.x*in_*1.1f,2.2f,bn.y*in_*1.1f)-v3(sinf(k.yaw),0,cosf(k.yaw))*(in_*.45f),.62f,.72f);
                return;
            }
            // Forgiving sliding wall bounce with sparks & screen shake!
            float tvx=vx+bn.x*(in_*1.18f+1.4f), tvz=vz+bn.y*(in_*1.18f+1.4f);
            if(hypotf(tvx,tvz)>0.5f) k.yaw=remainderf(atan2f(tvx,tvz),6.2831853f);
            k.speed*=1.f-std::min(.30f,in_*.024f);
            if(k.speed>0) k.speed=std::max(0.f,k.speed-(k.speed>9?4.f:1.5f)*DT);
            k.lean*=.82f; if(i==0) dip*=.82f; k.wob=std::min(.65f,k.wob+in_*.022f);
            if(i==0) wallScrapeT=std::min(1.f,wallScrapeT+.35f+in_*.04f);
            if(in_>0.8f) events.push_back({HIT_RAIL,i,std::min(1.f,in_/8.f)});
            n=T.project(k.x,k.z,q.i);
        }
    } else {
        float bar=T.bar()-.40f; int side=n.d>0;
        const bool hasRail=(T.rail[n.i]>>side&1)!=0;
        const float outerLim=hasRail?bar:(T.def.half+5.8f);
        if(fabsf(n.d)>outerLim&&(!hasRail||fabsf(n.d)<bar+2.5f)){
            float sg=side?1:-1, push_=fabsf(n.d)-outerLim, in_=std::max(0.f,sg*k.lat); rt=simd_make_float2(T.t[n.i].y,-T.t[n.i].x); k.x-=rt.x*sg*push_; k.z-=rt.y*sg*push_; n.d=sg*outerLim;
            const float headOnCos=av>1.f?in_/av:0.f;
            if(in_>(in.manual?ARC.rail*1.32f:11.f)&&(!in.manual||headOnCos>.65f)&&k.safe<=0&&!k.done){ k.d=n.d; k.hint=n.i; count(i,n.s); events.push_back({HIT_RAIL,i,1}); fall(i,-1,v3(-rt.x*sg*in_*1.25f,2.2f,-rt.y*sg*in_*1.25f)-v3(sinf(k.yaw),0,cosf(k.yaw))*(in_*.5f),.62f,.72f); return; }
            if(sg*e>0) k.yaw=th-e*.18f; k.shove=std::min(k.shove*sg,0.f)*sg-sg*std::min(2.2f,in_*.26f+.6f); k.speed*=1-std::min(.32f,in_*.028f); if(k.speed>0) k.speed=std::max(0.f,k.speed-(k.speed>9?5.f:2.f)*DT); if(!in.manual) k.steer*=.6f; else if(k.steer*sg>0) k.lean*=.88f; k.wob=std::min(.65f,k.wob+in_*.025f); if(i==0) wallScrapeT=std::min(1.f,wallScrapeT+.35f+in_*.04f); if(in_>0.8f) events.push_back({HIT_RAIL,i,std::min(1.f,in_/8.f)});
        }
    }
    k.d=n.d; k.hint=n.i; count(i,n.s);
    // wheels on the ground
    float sx=sinf(k.yaw)*.73f, sz=cosf(k.yaw)*.73f, hf=T.ground(k.x+sx,k.z+sz,T.project(k.x+sx,k.z+sz,n.i),k.y), hr=T.ground(k.x-sx,k.z-sz,T.project(k.x-sx,k.z-sz,n.i),k.y), g=(hf+hr)/2;
    float slope=(hf-hr)/1.46f, climb=k.speed*slope; k.grade=mix(k.grade,atanf(slope),ease(k.air?3:26)); k.vy-=2.0f*G*DT; k.y+=k.vy*DT; if(k.y<=g+.012f){ float down=climb-k.vy; if(k.air&&i==0&&in.manual){ forkVel+=std::min(2.2f,down*.34f); shockVel+=std::min(2.0f,down*.30f); } if(k.air&&down>2.2f){ events.push_back({LAND,i,std::min(1.f,down/8)}); k.wob=std::min(1.f,k.wob+down*.04f); } k.y=g; k.vy=climb; k.air=0; } else if(k.y>g+.10f) k.air=1;
    if(i==0&&in.manual){
        // The road under each wheel, step by step: kerbs, joints and the grain of the tarmac go into the springs, not into the rider.
        const float ds=k.speed*DT; odo=fmodf(odo+ds,4096.f);
        auto grain=[&](float at){ return (.0075f+.045f*k.off)*(vnoise(at*.42f,3.f)-.5f)+(.0040f+.030f*k.off)*(vnoise(at*1.9f,7.f)-.5f); };
        const float rf=hf+grain(odo+frame.base), rr=hr+grain(odo);
        if(roadKnown&&!k.air&&fabsf(ds)<2.f){
            const float even=tanf(k.grade)*ds; auto step=[&](float now,float before){ return std::clamp(now-before-even,-.03f,.03f); };
            if(wheelie<=.005f) fork+=step(rf,roadF); if(stoppie<=.005f) shock+=step(rr,roadR);
        }
        roadF=rf; roadR=rr; roadKnown=!k.air;
    }
    k.wheel=fmodf(k.wheel+k.speed*DT/.31f,6.2831853f);
    // off-course recovery: in open-world CITY Free Roam NEVER snap back to a circuit; R snaps cleanly to nearest street!
    if(open){
        if(!in.manual){ bool stuck=(k.speed<3.f&&clock>3.f)&&!(size_t(i)<cruise.size()&&cruise[size_t(i)].wait>0.f&&cruise[size_t(i)].wait<40.f); k.stuck=stuck?k.stuck+DT:0; }
        if((!in.manual&&k.stuck>3.5f)||k.y<.4f||in.reset||(mode==MODE_STUNT&&stunt::outside(k.x,k.z)>35.f)){
            if(mode==MODE_STUNT){ placeAt(k,stunt::START_X,stunt::START_Z,stunt::START_YAW,0.f); if(i==0) resetStunts(); events.push_back({RESET,i,1}); return; }
            if(openDrag()){ resetDrag(i,in.manual?0.f:12.f); return; }
            const CityGrid& G=cityGrid();
            { float wx=k.x,wz=k.z,wy=0; if(G.fastRoadPose(wx,wz,k.y,wy)){ if(fabsf(remainderf(wy-k.yaw,6.2831853f))>1.5708f) wy+=float(M_PI); placeAt(k,wx,wz,wy,in.manual?0.f:12.f,k.y); if(i==0) resetStunts(); events.push_back({RESET,i,1}); return; } }
            float rx=k.x,rz=k.z,ryaw=k.yaw; G.backOnStreet(rx,rz,ryaw);
            placeAt(k,rx,rz,ryaw,in.manual?0.f:12.f);
            if(i==0) resetStunts();
            events.push_back({RESET,i,1});
        }
    } else {
        // in town, whoever has missed a corner would race on along another street: back to the course with them
        if(!in.manual){ bool lost=(fabsf(n.d)>H+2.5f&&(k.speed<9||(!T.own.empty()&&fabsf(n.d)>H+6.f)))||fabsf(e)>1.9f; k.stuck=lost?k.stuck+DT:0; }
        if((!in.manual&&k.stuck>1.8f)||fabsf(n.d)>58||k.y<.4f||in.reset){ place(k,k.s,std::clamp(k.d,-2.f,2.f),in.manual?0:12); if(i==0) resetStunts(); events.push_back({RESET,i,1}); }
    }
}

// Legacy strike hook kept disabled (Underground Moto has zero Road Rash combat)
bool Race::strike(int,int){ return false; }

// handlebars and elbows: clean wheel-to-wheel rubbing physics without health/knockouts
void Race::contact(){
    const Track&T=*trk; const int n=int(b.size());
    if(openCity()||openDrag()){
        for(int i=0;i<n;i++) for(int j=i+1;j<n;j++){
            Body&p=b[i], &q=b[j]; if(p.state!=RIDING||q.state!=RIDING||p.done||q.done) continue;
            float dx=q.x-p.x, dz=q.z-p.z, d=hypotf(dx,dz); if(d>=1.35f||d<1e-4f) continue;
            float nx=dx/d, nz=dz/d, m=(1.35f-d)*.5f;
            if(isBlocker(j)){
                // One glancing penalty per encounter, never an instant arrest.
                if(i==0&&!pursuit.struck){
                    pursuit.struck=true;
                    p.speed*=.68f;
                    p.wob=std::max(p.wob,.52f);
                    events.push_back({BUMP,0,.8f});
                }
                continue;
            }
            p.x-=nx*m; p.z-=nz*m; q.x+=nx*m; q.z+=nz*m;
            p.wob=std::min(.7f,p.wob+.12f); q.wob=std::min(.7f,q.wob+.12f);
            events.push_back({BUMP,i,.35f});
        }
        return;
    }
    for(int i=0;i<n;i++)for(int j=i+1;j<n;j++){ Body&p=b[i],&q=b[j]; if(p.state==AWAY||q.state==AWAY) continue; float g=gap(q.s,p.s); if(fabsf(g)>2.2f) continue; float dd=q.d-p.d;
        if(p.state==RIDING&&q.state==RIDING){ if(fabsf(dd)>=.78f) continue; float sg=dd>=0?1:-1;
            if(fabsf(g)>1.3f&&fabsf(dd)<.45f){ Body&back=g>0?p:q,&front=g>0?q:p; float c=back.speed-front.speed; if(c<=0) continue; if(c>17&&back.safe<=0&&front.safe<=0){ fall(g>0?i:j,-1,v3(0,3,0),.5f,.85f); continue; } back.speed-=c*.70f; front.speed+=c*.12f; back.wob=std::min(.8f,back.wob+c*.025f); front.wob=std::min(.8f,front.wob+c*.025f); if(c>2) events.push_back({BUMP,g>0?i:j,std::min(1.f,c/10)}); }
            else if(fabsf(g)<=1.75f){ float m=(.78f-fabsf(dd))/2, rel=(p.lat-q.lat)*sg; sideways(T,p,-sg*m); sideways(T,q,sg*m); if(rel>.4f){ const float mp=bikeList()[p.bike].tough, mq=bikeList()[q.bike].tough, u=mq/(mp+mq); p.shove-=sg*rel*1.0f*u; q.shove+=sg*rel*1.0f*(1-u); p.wob=std::min(.8f,p.wob+rel*.025f); q.wob=std::min(.8f,q.wob+rel*.025f); events.push_back({BUMP,i,std::min(1.f,rel/6)}); } } continue; }
        for(int s=0;s<2;s++){ Body&r=s?q:p,&o=s?p:q; int ri=s?j:i; if(r.state!=RIDING||o.state==RIDING||r.safe>0||fabsf(g)>1.2f||fabsf(dd)>.72f||r.speed<6) continue; float c=r.speed; r.safe=.8f; events.push_back({BUMP,ri,1}); if(c>26&&rnd()<.5f) fall(ri,-1,v3(0,2.6f,0)); else { r.speed*=.78f; r.wob=std::min(1.f,r.wob+.55f); r.vy+=1.2f; } } }
}

void Race::updateOutrun(){
    nearRival=-1;
    if(rivalInviteCd>0.f) rivalInviteCd=std::max(0.f,rivalInviteCd-DT);
    if(rivalInviteT>0.f){
        rivalInviteT=std::max(0.f,rivalInviteT-DT);
        if(rivalInviteT<=0.f){ rivalInvite=-1; rivalInviteCd=18.f; }
    }
    if(b.size()<2||b[0].state==AWAY) return;
    if(mode==MODE_ROAM&&outrunRival<0&&b[0].state==RIDING){
        float best=openCity()?56.f:40.f;
        for(int i=1;i<int(b.size());i++){
            if(i>=COP()||b[i].state!=RIDING) continue;
            float d=openCity()?hypotf(b[i].x-b[0].x,b[i].z-b[0].z):(fabsf(gap(b[i].s,b[0].s))+fabsf(b[i].d-b[0].d)*1.5f);
            if(d<best){ best=d; nearRival=i; }
        }
        if(rivalInvite>0){
            if(rivalInvite>=COP()||b[rivalInvite].state!=RIDING||pursuit.heat>0||
               hypotf(b[rivalInvite].x-b[0].x,b[rivalInvite].z-b[0].z)>95.f){
                rivalInvite=-1; rivalInviteT=0.f; rivalInviteCd=12.f;
            }
        } else if(nearRival>0&&pursuit.heat==0&&clock>4.f&&rivalInviteCd<=0.f){
            rivalInvite=nearRival; rivalInviteT=6.5f;
            events.push_back({HORN,nearRival,.85f});
        }
    } else if(outrunRival>=0||pursuit.heat>0){ rivalInvite=-1; rivalInviteT=0.f; }
    if(outrunRival>=1&&outrunRival<int(b.size())&&outrunResult==0&&clock>0&&!b[0].done){
        if(openCity()){
            float dx=b[0].x-b[outrunRival].x, dz=b[0].z-b[outrunRival].z;
            // Both headings must agree on the lead. A perpendicular turn is not a pass.
            const float ahead=dx*sinf(b[0].yaw)+dz*cosf(b[0].yaw);
            const float along=dx*sinf(b[outrunRival].yaw)+dz*cosf(b[outrunRival].yaw);
            outrunGap=ahead*along>0?copysignf(std::min(fabsf(ahead),fabsf(along)),ahead):0.f;
        } else {
            outrunGap=(b[0].prog-b[outrunRival].prog)-outrunBase;
        }
        if(outrunGap>=outrunTarget){
            outrunResult=1; events.push_back({OUTRUN_WIN,0,clock,outrunRival});
            if(mode==MODE_OUTRUN){ b[0].done=clock; b[0].place=1; b[outrunRival].place=2; events.push_back({FINISH,0,clock}); }
            else { outrunRival=-1; outrunResult=0; outrunGap=0; }
        } else if(outrunGap<=-outrunTarget){
            outrunResult=-1; events.push_back({OUTRUN_LOSE,0,clock,outrunRival});
            if(mode==MODE_OUTRUN){ b[0].done=clock; b[0].place=2; b[outrunRival].place=1; events.push_back({FINISH,0,clock}); }
            else { outrunRival=-1; outrunResult=0; outrunGap=0; }
        }
    }
}

void Race::step(const Input&p){
    const size_t firstEvent=events.size();
    if(passTime>0&&(passTime-=DT)<=0) breakPassChain();
    if(chronoSectorT>0) chronoSectorT=std::max(0.f,chronoSectorT-DT);
    float was=clock; t+=DT; clock+=DT; tick++;
    for(int k=1;k<=3;k++) if(was<-k&&clock>=-k) events.push_back({COUNT,-1,float(k)});
    if(was<0&&clock>=0){ clock=0; events.push_back({GO,-1,1}); }
    traffic(); const int cop=COP();
    for(int i=0;i<int(b.size());i++){
        Body&k=b[i]; if(k.state==AWAY) continue;
        if(isBlocker(i)) continue;
        if(k.state!=RIDING){ tumble(i); continue; }
        if(openDrag()&&k.done){
            // Short runoff beyond the gantry. Never steer back onto the circuit.
            k.throttle=k.nitro=0; k.brake=1;
            k.speed=std::min(9.f,std::max(0.f,k.speed-6.f*DT));
            k.yaw=1.5707963f; k.lean*=expf(-8*DT); k.pitch*=expf(-8*DT);
            k.x=std::min(CityGrid::DRAG_X1-1.f,k.x+k.speed*DT);
            k.wheel+=k.speed*DT/.31f;
            continue;
        }
        const float runoff=std::string(trk->def.route)=="sommet"||std::string(trk->def.route)=="rossetti"||(trk->longWay()&&k.s<trk->turnBack+200)?0.f:24.f;          // on top of the hill, on Place Rossetti and in the garden of the villa one stops and looks
        move(i, i==0&&!k.done&&!busted ? p : i==0 ? autopilot(0,99,busted?0:runoff) : k.done ? autopilot(i,99,runoff) : rival(i));
    }
    stuntStep();
    resolveCarCollisions();
    if(clock>0){ contact(); updateOutrun(); }
    if(int(b.size())>cop&&(openCity()||mode==MODE_CIRCUIT||mode==MODE_SPRINT)) police();
    if(passChain){
        if(busted||p.reset||b[0].state!=RIDING) breakPassChain();
        for(size_t j=firstEvent;j<events.size();++j){
            const auto& e=events[j];
            if(e.rider==0&&(e.kind==HIT_RAIL||e.kind==RESET||e.kind==HIT_CAR||e.kind==CLIP||e.kind==BUMP))
                breakPassChain();
        }
    }
    rank();
}
void Race::rank(){
    const int n=fieldSize();
    if(mode==MODE_OUTRUN&&outrunRival>=1&&outrunRival<n){
        if(!b[0].done){ b[0].place=(outrunGap>=0)?1:2; b[outrunRival].place=(outrunGap>=0)?2:1; }
        return;
    }
    if(mode==MODE_DRIFT||mode==MODE_STUNT){
        b[0].place=(driftScore+driftChain*driftMul>=driftTarget)?1:2;
        return;
    }
    if(mode==MODE_CHRONO){
        const int m=chronoMedalNow();
        b[0].place=(m==3)?1:(m==2)?2:(m==1)?3:4;
        return;
    }
    for(int i=0;i<n;i++){ int pl=1; for(int j=0;j<n;j++) if(j!=i){ const Body&x=b[j],&y=b[i]; bool ahead=x.done&&y.done?x.done<y.done:x.done?true:y.done?false:x.prog>y.prog||(x.prog==y.prog&&j<i); pl+=ahead; } b[i].place=pl; }
}
Input Race::autopilot(int i,float lane,float cap,float keen) const {
    const Body&k=b[i]; const Track&T=*trk; float v=std::max(k.speed,5.f), look=6+v*.78f, tgt=lane>50?T.val(T.line,k.s+6+v*.60f):lane, eMax=lerpf(.44f,.16f,sstep(8,60,v));
    if(!T.roomL.empty()) tgt=std::clamp(tgt,-T.val(T.roomL,k.s+look),T.val(T.roomR,k.s+look));
    float cv=T.val(T.curv,k.s+v*.10f), want=atanf((tgt-k.d)/look)+cv*v*.30f/4.2f;
    Input in; in.steer=std::clamp(want/eMax,-1.f,1.f);
    float lim=std::min(cap,T.val(T.vmax,k.s+v*.06f)*keen); in.throttle=k.speed<lim?1:.15f; in.brake=std::clamp((k.speed-lim-.6f)*.35f,0.f,1.f); if(in.brake>.05f) in.throttle=0; if(cap<=0){ in.throttle=0; in.brake=.7f; } return in;          // told to stop: stay stopped, no creeping on
}
