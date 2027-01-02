#include "game.h"
#include "pad.h"
#include <cstdlib>
#include <cstdio>
#include <filesystem>
#include <unistd.h>

#define CHECK(x) do { if(!(x)){ std::fprintf(stderr,"FAILED line %d: %s\n",__LINE__,#x); std::exit(1); } } while(0)

// The tests exercise the production game state without an audio or video device.
void Sound::stop(){}
void Sound::play(int,float,float,int,float,int){}
void Sound::impact(const Race&,const Event&,float,float){}
// Launching a ride pulls these in; no test ever reaches the moment the world is loaded or the screen wiped.
void Renderer::loadModels(){}
std::shared_ptr<World> Renderer::build(const TrackDef&,std::function<void(float,const char*)>){ return nullptr; }
void Reel::clear(){}

struct CareerTest {
    static void run(){
        Renderer renderer{};
        renderer.w=std::make_shared<World>();
        std::vector<uint16_t> cells(2*World::CELL_LAMPS,65535);
        cells[World::CELL_LAMPS]=7;
        renderer.w->indexLights(cells);
        CHECK(!renderer.w->lightsNear(Track::ORG+2,Track::ORG+2));
        CHECK(!renderer.w->lightsNear(Track::ORG-1,Track::ORG+2));
        auto nearby=renderer.w->lightsNear(Track::ORG+18,Track::ORG+2);
        CHECK(nearby&&nearby->ids[0]==7&&nearby->ids[1]==65535);
        renderer.w->indexLights({});
        CHECK(!renderer.w->lightsNear(Track::ORG+18,Track::ORG+2));
        renderer.w->trk.def=trackList()[0];
        Game g(renderer,"");
        g.bike=STARTER_BIKE;
        g.crew=CREW_APEX;
        g.save.n["fueled_once"]=1;
        g.save.n["visited_meet"]=1;
        g.save.n["cash"]=5000;
        renderer.w->trk.def=trackList()[size_t(townTrack())];
        for(int i=0;i<6;++i){
            CHECK(g.nextMission()==i);
            const auto& m=missionList()[i];
            g.runningMission=g.activeMission=i;
            g.race.mode=m.mode;
            g.race.styleScore=i==0?1000000.f:100.f;
            g.freeBike=true;
            const int before=g.cash(), rep=g.totalRep();
            g.autoSetGps();
            CHECK(g.gpsPoi==-1);
            g.grantRewards(true,1,false);
            CHECK(g.cash()==before&&g.totalRep()==rep&&!g.missionDone(i));
            g.freeBike=false;
            g.grantRewards(true,1,false);
            const int bonus=i==0?int(.15f*m.rep):5;
            CHECK(g.totalRep()==rep+m.rep+bonus&&g.cash()==before+m.cash+5*bonus);
            CHECK(g.missionDone(i)&&g.activeMission==i+1);
            CHECK(g.storyStage()==(i<2?3:i<5?4:5));
        }
        g.autoSetGps();
        CHECK(g.gpsPoi>=0);
        g.shopKind=-1;
        CHECK(!g.unlockStyle(0,0));
        g.shopKind=0;
        int before=g.cash();
        CHECK(g.unlockStyle(0,0)&&g.cash()==before-150);
        CHECK(g.unlockStyle(0,0)&&g.cash()==before-150);
        g.bike=1;
        CHECK(!g.unlockStyle(0,0));
        for(int i=0;i<12;i++){
            CHECK(g.pauseRow(simd_make_float2(960,210+60*i))==i);
            CHECK(g.pauseRow(simd_make_float2(960,261+60*i))==-1);
        }
        // Garage 3D: controller orbit/zoom and dual day/night lighting preview without purchase or save mutation.
        g.dayTime=19.1f; g.tod=TOD_SUNSET;
        const int cashBefore=g.cash();
        g.shedLight=0; g.shedYaw=g.shedPitch=g.shedZoom=0.f;
        CHECK(fabsf(g.shedPreviewHour()-19.1f)<.01f);
        g.shedLight=1; CHECK(fabsf(g.shedPreviewHour()-13.0f)<.01f);
        g.shedLight=2; CHECK(fabsf(g.shedPreviewHour()-23.2f)<.01f);
        CHECK(g.cash()==cashBefore&&g.tod==TOD_SUNSET&&fabsf(g.dayTime-19.1f)<.01f);
        // Verify shedCamera orbit & zoom respond cleanly and stay above ground.
        Track flat; flat.def=trackList()[1]; flat.n=256; flat.len=256;
        for(int i=0;i<flat.n;++i) flat.p.push_back(simd_make_float2(float(i),0));
        flat.t.assign(flat.n,simd_make_float2(1,0)); flat.y.assign(flat.n,10);
        flat.bank.assign(flat.n,0); flat.curv.assign(flat.n,0); flat.line.assign(flat.n,0);
        flat.vmax.assign(flat.n,50); flat.brk.assign(flat.n,0); flat.rail.assign(flat.n,0);
        const float3 bikePos=v3(100,10,0);
        const Camera c0=shedCamera(flat,bikePos,0,0,0,0,0);
        const Camera cZoom=shedCamera(flat,bikePos,0,0,0,0,1.f);
        const Camera cOrb=shedCamera(flat,bikePos,0,0,1.57f,0,0);
        CHECK(simd_distance(cZoom.eye,bikePos)<simd_distance(c0.eye,bikePos)-1.0f);
        CHECK(cZoom.fov<c0.fov-4.f);
        CHECK(simd_distance(cOrb.eye,c0.eye)>2.f);
        CHECK(c0.eye.y>=10.3f&&cZoom.eye.y>=10.3f&&cOrb.eye.y>=10.3f);

        // S1.12: Chase & Helmet (EYES) camera behavior at 3 speeds (50 / 140 / 240 km/h) + wheelie clearance.
        {
            Race rc; rc.trk=&flat; rc.b.resize(1);
            rc.b[0].x=100; rc.b[0].y=10; rc.b[0].z=0; rc.b[0].yaw=1.5707963f; rc.b[0].s=100;
            float chaseBack[3]{}, chaseFov[3]{}, eyeAtY[3]{};
            const float spds[3]={50.f/3.6f, 140.f/3.6f, 240.f/3.6f};
            for(int k=0;k<3;++k){
                rc.b[0].speed=spds[k]; rc.b[0].throttle=.9f; rc.b[0].pitch=0.f;
                CamRig rigC{}; Camera cc=cameraFor(rc,0,CHASE,rigC,1/60.f,0.f);
                chaseBack[k]=100.f-cc.eye.x; chaseFov[k]=cc.fov;
                CamRig rigE{}; Camera ce=cameraFor(rc,0,EYES,rigE,1/60.f,0.f);
                eyeAtY[k]=ce.at.y-ce.eye.y;
                CHECK(cc.eye.y>10.4f&&ce.eye.y>10.8f);
            }
            CHECK(chaseBack[0]<chaseBack[1]&&chaseBack[1]<chaseBack[2]);
            CHECK(chaseFov[0]<chaseFov[1]&&chaseFov[1]<chaseFov[2]);
            // At 240 km/h, 1st-person gaze lifts gently toward the horizon while keeping the 3D handlebar cluster in frame.
            CHECK(eyeAtY[2]>eyeAtY[0]+.12f&&eyeAtY[2]<-2.0f);
            // During a steep wheelie, chase camera pulls back & clears rider head cleanly.
            rc.b[0].speed=30.f; rc.b[0].pitch=-.38f;
            CamRig rigW{}; Camera cw=cameraFor(rc,0,CHASE,rigW,1/60.f,0.f);
            CHECK((100.f-cw.eye.x)>chaseBack[1]&&cw.eye.y>11.8f);
        }

        // Gang jobs: members only, paid on success, lost on time-out or on a fall where the goods would break.
        {
            Game c(renderer,"");
            renderer.w->trk.def=trackList()[size_t(townTrack())]; enterCity("nice");
            auto job=[&](const char* id){ for(int i=0;i<int(contractList().size());i++) if(std::string(contractList()[size_t(i)].id)==id) return i; return -1; };
            c.crew=CREW_APEX; c.race.trk=&renderer.w->trk; c.race.mode=MODE_ROAM; c.race.b.assign(1,Body{}); c.race.clock=10;
            CHECK(!c.startContract(job("passes")));                                  // another gang's job
            c.crew=CREW_PHANTOMS; const int had=c.cash();
            CHECK(c.startContract(job("passes"))&&c.job.on());
            c.race.nearMisses+=7; c.stepContract(); CHECK(c.job.on()&&c.cash()==had);
            c.race.nearMisses+=1; c.stepContract(); CHECK(!c.job.on()&&c.cash()==had+1000&&c.totalRep()==132&&c.crewRep(CREW_PHANTOMS)==132.f);
            c.stepContract(); CHECK(c.cash()==had+1000);                             // paid once
            CHECK(c.startContract(job("passes")));
            c.race.clock+=151.f; c.stepContract(); CHECK(!c.job.on()&&c.cash()==had+1000);
            c.crew=CREW_APEX;
            CHECK(c.startContract(job("whisky"))&&c.gpsPoi>=0&&c.job.limit>30.f);
            c.contractEvent({FELL,1,1.f}); CHECK(c.job.on());                         // somebody else's fall
            c.contractEvent({FELL,0,1.f}); CHECK(!c.job.on());
            CHECK(c.startContract(job("tournee")));
            for(int k=0;k<3;k++){ CHECK(c.job.on()&&c.gpsPoi>=0); const CityPoi&q=cityPoiList()[size_t(c.gpsPoi)]; c.race.b[0].x=q.wx; c.race.b[0].z=q.wz; c.stepContract(); }
            CHECK(!c.job.on()&&c.cash()==had+2100);

            // Rank gifts: the jacket at 300 REP, the paint at 800, the bike at 2800, handed over once.
            c.save.n["crew_rep_"+std::to_string(CREW_APEX)]=0;
            CHECK(!c.paintUnlocked(GANG_PAINT+CREW_APEX)&&c.paintUnlocked(0));
            CHECK(c.gangGifts(CREW_APEX,0,100).empty());
            CHECK(c.gangGifts(CREW_APEX,100,350).find("BLOUSON")!=std::string::npos);
            c.save.n["crew_rep_"+std::to_string(CREW_APEX)]=800; CHECK(c.paintUnlocked(GANG_PAINT+CREW_APEX));
            const std::string cruiser=bikeList()[size_t(gangStyle(CREW_APEX).bike)].id;
            CHECK(c.save.get("own_"+cruiser)<.5f&&c.gangGifts(CREW_APEX,800,2900).find("MOTO")!=std::string::npos);
            CHECK(c.save.get("own_"+cruiser)>.5f&&c.save.get("paint_"+cruiser)==float(GANG_PAINT+CREW_APEX));
            CHECK(c.gangGifts(CREW_APEX,2900,3000).empty());
            CHECK(int(paintList().size())==GANG_PAINT+CREW_COUNT);
        }

        // S6.30 & S6.33: Full career economy simulation (losses, upgrades, 2nd bike, endgame, rematch anti-duplication & reload).
        {
            Game c(renderer,"");
            c.bike=STARTER_BIKE;
            c.crew=-1;
            const auto& ML=missionList();
            CHECK(c.cash()==500&&c.storyStage()==0&&c.missionsDoneCount()==0);

            // Mission 1 clears on podium (2nd place) on starter Nineteen 500 -> unlocks Chapter 2 (gang).
            renderer.w->trk.def=trackList()[size_t(townTrack())];
            c.runningMission=c.activeMission=0;
            c.race.mode=ML[0].mode;
            c.race.styleScore=0.f; c.race.nearMisses=0; c.race.perfectShifts=0;
            c.grantRewards(false,2,false);
            CHECK(c.missionDone(0)&&c.lastMissionWon&&c.storyStage()==1);
            CHECK(c.cash()==500+ML[0].cash);

            // Join gang (+$1,500 one-time bonus) & refuel at station -> first upgrade affordable after 1 mission.
            c.joinCrew(CREW_APEX);
            CHECK(c.crew==CREW_APEX&&c.storyStage()==2);
            const int cashAfterGang=c.cash();
            CHECK(cashAfterGang==500+ML[0].cash+1500);
            // Switching gang later must NOT duplicate the one-time $1,500 gang bonus.
            c.joinCrew(CREW_REDLINE);
            CHECK(c.cash()==cashAfterGang);
            c.joinCrew(CREW_APEX);
            c.refuelAtStation(false);
            CHECK(c.fueledOnce()&&c.storyStage()==3);
            const int up1Cost=partCost(UP_TIRES,1);
            CHECK(c.cash()>=up1Cost); // First upgrade reachable after 1 mission
            c.save.n["cash"]=float(c.cash()-up1Cost);
            c.save.n["up_"+bikeList()[STARTER_BIKE].id+"_"+std::to_string(UP_TIRES)]=1.f;

            // Simulate a loss on Mission 2 (4th place): consolation payout only, mission stays incomplete.
            c.runningMission=c.activeMission=1;
            c.race.mode=ML[1].mode;
            const int beforeLoss=c.cash();
            c.grantRewards(false,4,false);
            CHECK(!c.missionDone(1)&&!c.lastMissionWon&&c.cash()==beforeLoss+350);

            // Win Mission 2 -> 2nd bike (Scapegoat 700, $4,500) is affordable within 2 cleared missions even after an upgrade & a loss!
            c.grantRewards(true,1,false);
            CHECK(c.missionDone(1)&&c.lastMissionWon);
            const int secondBike=3; // SCAPEGOAT 700 ($4,500)
            CHECK(bikePrice(secondBike)==4500&&c.cash()>=bikePrice(secondBike));
            c.save.n["cash"]=float(c.cash()-bikePrice(secondBike));
            c.save.n["own_"+bikeList()[secondBike].id]=1.f;
            CHECK(c.ownsBike(secondBike));

            // Replaying an already-cleared mission (m01) must pay reduced rematch purse, NEVER duplicating full reward.
            c.runningMission=0; c.race.mode=ML[0].mode; c.race.styleScore=0.f;
            const int cashPreRematch=c.cash(), repPreRematch=c.totalRep();
            c.grantRewards(true,1,false);
            CHECK(!c.lastMissionWon);
            CHECK(c.cash()-cashPreRematch==missionRematchCash(ML[0]));
            CHECK(c.totalRep()-repPreRematch==missionRematchRep(ML[0]));
            CHECK(missionRematchCash(ML[0])<ML[0].cash&&missionRematchRep(ML[0])<ML[0].rep);

            // Complete all remaining missions through m20 (Finale).
            c.save.n["visited_meet"]=1.f;
            for(int i=2;i<int(ML.size());++i){
                for(const auto& td:trackList()) if(td.id==ML[size_t(i)].trackId){ renderer.w->trk.def=td; break; }
                c.runningMission=c.activeMission=i;
                c.race.mode=ML[size_t(i)].mode;
                c.race.styleScore=0.f;
                c.grantRewards(true,1,ML[size_t(i)].mode==MODE_OUTRUN);
                CHECK(c.missionDone(i)&&c.lastMissionWon);
            }
            CHECK(c.missionsDoneCount()==int(ML.size())&&c.nextMission()==-1&&c.activeMission==-1);
            CHECK(c.storyStage()==6&&c.save.get("career_complete")>.5f);

            // Replaying Finale m20 pays rematch cap ($1,800 / 300 REP) instead of $12,000 / 1,800 REP.
            const int finaleIdx=int(ML.size())-1;
            renderer.w->trk.def=trackList()[0];
            c.runningMission=finaleIdx; c.race.mode=ML[size_t(finaleIdx)].mode; c.race.styleScore=0.f;
            const int cashBeforeF=c.cash(), repBeforeF=c.totalRep();
            c.grantRewards(true,1,false);
            CHECK(!c.lastMissionWon&&c.cash()-cashBeforeF==1800&&c.totalRep()-repBeforeF==300);
            CHECK(c.missionsDoneCount()==int(ML.size())&&c.nextMission()==-1);

            // Persist endgame save to an isolated temp path and verify clean reload.
            namespace fs=std::filesystem;
            const fs::path tmpDir=fs::temp_directory_path()/("hr-career-test-"+std::to_string(getpid()));
            fs::create_directories(tmpDir);
            const std::string savePath=(tmpDir/"career.txt").string();
            c.save.file=savePath;
            CHECK(c.save.store());

            Game reloaded(renderer,"");
            reloaded.save.load(savePath);
            CHECK(reloaded.missionsDoneCount()==int(ML.size())&&reloaded.nextMission()==-1);
            CHECK(reloaded.cash()==c.cash()&&reloaded.totalRep()==c.totalRep());
            CHECK(reloaded.ownsBike(secondBike)&&reloaded.save.get("career_complete")>.5f);
            fs::remove_all(tmpDir);
        }
        // A career saved before the circuit missions keeps everything it won; the first of them simply becomes the next race.
        {
            Game old(renderer,"");
            for(int i=1;i<=10;i++) old.save.n["mis_m"+std::string(i<10?"0":"")+std::to_string(i)]=1;
            CHECK(old.missionsDoneCount()==10&&old.nextMission()==missionIndex("c01"));
            CHECK(old.missionDone(missionIndex("m10"))&&!old.missionDone(missionIndex("m11")));
        }

        // Free ride lends every bike; a new career owns the smallest one alone, whatever was ridden before.
        {
            Game n(renderer,"");
            for(int i=0;i<BIKES();++i) CHECK(i==STARTER_BIKE?bikePrice(i)==0&&n.ownsBike(i):bikePrice(i)>0&&!n.ownsBike(i));
            for(int i=0;i<BIKES();++i){
                n.wipe=-1; n.pick=n.loaded=townTrack(); n.freeIsRace=false; n.freeBikeIdx=i;
                n.launchFreeRide();
                CHECK(n.freeBike&&n.bike==i&&!n.ownsBike(i)==(i!=STARTER_BIKE));
                n.saveGame(false);
                CHECK(int(n.save.get("bike",-1))==STARTER_BIKE);          // a borrowed bike never enters the career save
                n.wipe=-1; n.pick=n.loaded=townTrack();
                n.homeAction(0);
                CHECK(!n.freeBike&&n.bike==STARTER_BIKE);
            }
        }

        // S7.38: French localization sanity checks (no leftover English labels in career modes & parts).
        CHECK(std::string(modeName(MODE_ROAM))=="BALADE LIBRE");
        CHECK(std::string(partName(UP_ENGINE))=="CARTOGRAPHIE");
        CHECK(std::string(partName(UP_BRAKES))=="FREINS");
        CHECK(std::string(partName(UP_TIRES))=="PNEUS & SUSP.");
        CHECK(std::string(partName(UP_WEIGHT))=="ALLÈGEMENT");
        CHECK(std::string(stageName(0))=="ORIGINE"&&std::string(stageName(3))=="EXTRÊME");

        // S4.23: Aesthetic preview, cancel, insufficient-funds guard, basket purchase & per-bike reload.
        {
            Game s(renderer,"");
            s.bike=STARTER_BIKE;
            s.crew=CREW_APEX;
            s.shopKind=0;
            s.save.n["cash"]=2000;
            const int origPaint=s.paintNow(STARTER_BIKE);
            s.styleBeginDraft();
            CHECK(!s.styleDirty()&&s.styleBasketCost()==0);
            // Preview paint ($150) + finish ($500) + vinyl ($450) = $1,100 without spending cash.
            s.styleDraftPaint=(origPaint+2)%int(paintList().size());
            s.styleDraftTune.finish=2;
            s.styleDraftTune.vinyl=1;
            CHECK(s.styleDirty()&&s.styleBasketCost()==1100&&s.cash()==2000);
            // Cancel restores saved state with zero spend.
            s.styleCancelDraft();
            CHECK(!s.styleDirty()&&s.paintNow(STARTER_BIKE)==origPaint&&s.tuningOf(STARTER_BIKE).finish==0&&s.cash()==2000);

            // Preview again with insufficient funds: purchase must fail cleanly with zero partial charge.
            s.save.n["cash"]=800;
            s.styleBeginDraft();
            s.styleDraftPaint=(origPaint+2)%int(paintList().size());
            s.styleDraftTune.finish=2;
            s.styleDraftTune.vinyl=1;
            CHECK(!s.styleBuyDraft()&&s.cash()==800&&s.paintNow(STARTER_BIKE)==origPaint&&s.tuningOf(STARTER_BIKE).finish==0);

            // Fund cash and buy the preview basket once.
            s.save.n["cash"]=2000;
            CHECK(s.styleBuyDraft()&&s.cash()==900&&!s.styleDirty());
            CHECK(s.paintNow(STARTER_BIKE)==(origPaint+2)%int(paintList().size()));
            CHECK(s.tuningOf(STARTER_BIKE).finish==2&&s.tuningOf(STARTER_BIKE).vinyl==1);
            // Re-customising already-purchased paint/finish/vinyl on the same bike is now free ($0).
            s.styleDraftPaint=(origPaint+4)%int(paintList().size());
            s.styleDraftTune.finish=3;
            CHECK(s.styleDirty()&&s.styleBasketCost()==0&&s.styleBuyDraft()&&s.cash()==900);
            // Changes stay isolated per bike and survive save/reload.
            CHECK(s.tuningOf(0).finish==0&&s.tuningOf(0).vinyl==0);
            namespace fs=std::filesystem;
            const fs::path tmpDir=fs::temp_directory_path()/("hr-style-test-"+std::to_string(getpid()));
            fs::create_directories(tmpDir);
            const std::string sp=(tmpDir/"style.txt").string();
            s.save.file=sp;
            CHECK(s.save.store());
            Game r2(renderer,"");
            r2.save.load(sp);
            CHECK(r2.paintNow(STARTER_BIKE)==(origPaint+4)%int(paintList().size()));
            CHECK(r2.tuningOf(STARTER_BIKE).finish==3&&r2.tuningOf(STARTER_BIKE).vinyl==1&&r2.cash()==900);
            CHECK(r2.tuningOf(0).finish==0);
            fs::remove_all(tmpDir);
        }

        // S7.37: Separate engine/FX and radio/music volume controls in Options.
        {
            Game v(renderer,"");
            v.radioIdx=0; v.save.n["music"]=1.f;
            v.save.n["vol_fx"]=4.f; v.save.n["vol_music"]=4.f;
            v.sound.fxOn=1.f; v.sound.musicOn=1.f;
            const auto opts=v.options();
            CHECK(opts.size()==14&&std::string(opts[5].name)=="VOLUME MOTEUR"&&std::string(opts[6].name)=="VOLUME RADIO");
            // Step Engine volume down to 75% without touching Radio volume.
            v.setAudioVolume(false,-1);
            CHECK(fabsf(v.sound.fxOn.load()-.75f)<.01f&&fabsf(v.sound.musicOn.load()-1.f)<.01f);
            // Step Radio volume down to 50% without touching Engine volume.
            v.setAudioVolume(true,-1); v.setAudioVolume(true,-1);
            CHECK(fabsf(v.sound.fxOn.load()-.75f)<.01f&&fabsf(v.sound.musicOn.load()-.50f)<.01f);
            // When Radio is OFF, changing Radio volume must keep musicOn muted at 0.
            v.radioIdx=RADIO_OFF_IDX();
            v.setAudioVolume(true,1);
            CHECK(v.sound.musicOn.load()==0.f&&v.save.get("vol_music")==3.f);
        }

        // S6.32: Replayable Checkpoint Chrono — Gold/Silver/Bronze first-clear rewards, rematch cap,
        // personal best persistence, and clean abandon recovery.
        {
            Game ch(renderer,"");
            ch.bike=STARTER_BIKE;
            ch.crew=CREW_APEX;
            ch.save.n["cash"]=1000;
            renderer.w->trk.def=trackList()[0]; // "city"
            const ChronoTargets ct=chronoTargetsFor("city");
            ch.race.mode=MODE_CHRONO;
            ch.race.targetDist=ct.dist;
            ch.race.chronoGold=ct.gold; ch.race.chronoSilver=ct.silver; ch.race.chronoBronze=ct.bronze;
            ch.race.b.assign(1,{});
            ch.race.nearMisses=0;

            // Abandon mid-Chrono (b[0].done == 0): zero reward, zero PB/medal mutation, clean recovery.
            ch.race.clock=25.f;
            ch.race.b[0].done=0.f;
            ch.gone();
            ch.grantRewards(false,4,false);
            CHECK(ch.cash()==1000&&ch.totalRep()==0&&ch.lastChronoMedal==0&&!ch.lastChronoNewBest);
            CHECK(ch.save.get("chrono_best_city",0.f)==0.f&&ch.save.get("chrono_medal_city",0.f)==0.f);

            // First clear with Bronze -> pays Bronze tier ($600 / 100 REP) & records PB.
            ch.race.b[0].done=ct.bronze-1.f;
            ch.grantRewards(true,3,false);
            CHECK(ch.lastChronoMedal==1&&ch.lastChronoNewBest);
            CHECK(ch.cash()==1000+chronoTierCash(1)&&ch.totalRep()==chronoTierRep(1));
            CHECK(fabsf(ch.save.get("chrono_best_city")-(ct.bronze-1.f))<.01f&&ch.save.get("chrono_medal_city")==1.f);

            // Replay slower Bronze -> rematch purse only ($250 / 40 REP), PB unchanged, no duplicate tier payout.
            const int cashB=ch.cash(), repB=ch.totalRep();
            ch.race.b[0].done=ct.bronze-.2f;
            ch.grantRewards(true,3,false);
            CHECK(ch.lastChronoMedal==1&&!ch.lastChronoNewBest);
            CHECK(ch.cash()==cashB+250&&ch.totalRep()==repB+40);
            CHECK(fabsf(ch.save.get("chrono_best_city")-(ct.bronze-1.f))<.01f);

            // Upgrade directly to Gold -> pays ONLY Silver + Gold incremental delta ($900 + $1,500 = $2,400 / 400 REP) & updates PB.
            const int cashPreG=ch.cash(), repPreG=ch.totalRep();
            ch.race.b[0].done=ct.gold-2.f;
            ch.grantRewards(true,1,false);
            CHECK(ch.lastChronoMedal==3&&ch.lastChronoNewBest);
            CHECK(ch.cash()==cashPreG+chronoTierCash(2)+chronoTierCash(3));
            CHECK(ch.totalRep()==repPreG+chronoTierRep(2)+chronoTierRep(3));
            CHECK(ch.save.get("chrono_medal_city")==3.f&&fabsf(ch.save.get("chrono_best_city")-(ct.gold-2.f))<.01f);

            // Beat Gold PB again -> pays rematch + new-record bonus ($400 / 65 REP), never duplicating Gold tier.
            const int cashPrePB=ch.cash(), repPrePB=ch.totalRep();
            ch.race.b[0].done=ct.gold-3.5f;
            ch.grantRewards(true,1,false);
            CHECK(ch.lastChronoMedal==3&&ch.lastChronoNewBest);
            CHECK(ch.cash()==cashPrePB+400&&ch.totalRep()==repPrePB+65);

            // Persist & reload cleanly.
            namespace fs=std::filesystem;
            const fs::path tmpDir=fs::temp_directory_path()/("hr-chrono-test-"+std::to_string(getpid()));
            fs::create_directories(tmpDir);
            const std::string sp=(tmpDir/"chrono.txt").string();
            ch.save.file=sp;
            CHECK(ch.save.store());
            Game ch2(renderer,"");
            ch2.save.load(sp);
            CHECK(ch2.save.get("chrono_medal_city")==3.f&&fabsf(ch2.save.get("chrono_best_city")-(ct.gold-3.5f))<.01f);
            fs::remove_all(tmpDir);
        }

        // S7.34 & S7.38 (Gamepad-only UX): full controller navigation without mouse or keyboard-only dead-ends.
        {
            Game gp(renderer,"");
            gp.pad=DUALSENSE;
            gp.page=Game::HOME; gp.panel=Game::NOTHING;
            gp.bike=STARTER_BIKE;
            gp.manualGear=true;
            const auto opts=gp.options();
            CHECK(opts[7].value.find("R1/CARRÉ")!=std::string::npos);
            CHECK(opts[8].note&&std::string(opts[8].note).find("Triangle")!=std::string::npos);

            // Verify immediate DualSense detection & context-aware button mappings via padApplyState.
            uint32_t was=0; double again=0; bool held=false;
            auto pressPad=[&](uint32_t btn){
                Keys k{}; PadState p{}; p.kind=DUALSENSE; p.down=btn;
                padApplyState(gp,k,p,1.0,was,again,held);
                PadState rel{}; rel.kind=DUALSENSE; Keys k0{};
                padApplyState(gp,k0,rel,1.1,was,again,held);
                return k;
            };
            auto hasKey=[](const Keys& k,int code){ for(int v:k.pressed) if(v==code) return true; return false; };
            // Connected idle pad sets k.pad immediately on frame 1.
            { Keys k0{}; PadState idle{}; idle.kind=DUALSENSE; padApplyState(gp,k0,idle,0.5,was,again,held); CHECK(k0.pad==DUALSENSE); }
            // Home quick shortcuts: PAD_X -> Garage (K_B), PAD_BACK -> WorldMap (K_TAB).
            CHECK(hasKey(pressPad(PAD_X),K_B));
            CHECK(hasKey(pressPad(PAD_BACK),K_TAB));
            // WorldMap: PAD_X -> Clear GPS (K_C), PAD_BACK -> Close (K_TAB).
            gp.panel=Game::WORLDMAP;
            CHECK(hasKey(pressPad(PAD_X),K_C));
            CHECK(hasKey(pressPad(PAD_BACK),K_TAB));
            // Pause: PAD_BACK -> Quick WorldMap (K_TAB), PAD_START -> Resume (K_ESC).
            gp.page=Game::PAUSED; gp.panel=Game::NOTHING;
            CHECK(hasKey(pressPad(PAD_BACK),K_TAB));
            CHECK(hasKey(pressPad(PAD_START),K_ESC));
            // Course Rapide (FREERIDE with freeIsRace=true): all 5 rows (Circuit, Mode, Time, Bike, Launch) reachable + PAD_START instant launch.
            gp.page=Game::HOME; gp.freeIsRace=true; gp.gameMode=MODE_CIRCUIT; gp.open(Game::FREERIDE);
            CHECK(gp.panel==Game::FREERIDE&&gp.freeRow==0);
            CHECK(!gp.freeRideNav(pressPad(PAD_DOWN))&&gp.freeRow==1); // Mode row
            CHECK(!gp.freeRideNav(pressPad(PAD_LEFT))&&gp.gameMode==MODE_CHRONO); // Wraps to Chrono!
            CHECK(!gp.freeRideNav(pressPad(PAD_RIGHT))&&gp.gameMode==MODE_CIRCUIT);
            CHECK(!gp.freeRideNav(pressPad(PAD_DOWN))&&gp.freeRow==2); // Time row
            CHECK(!gp.freeRideNav(pressPad(PAD_DOWN))&&gp.freeRow==3); // Bike row
            const int b0=gp.freeBikeIdx;
            CHECK(!gp.freeRideNav(pressPad(PAD_RIGHT))&&gp.freeBikeIdx==(b0+1)%BIKES());
            CHECK(!gp.freeRideNav(pressPad(PAD_DOWN))&&gp.freeRow==4); // Launch CTA row
            CHECK(gp.freeRideNav(pressPad(PAD_START)));                // Instant launch via Options/Start
            CHECK(!gp.freeRideNav(pressPad(PAD_B))&&gp.panel==Game::NOTHING);
        }

        // S4.24: Live Dyno tuning preview, cancel without saving, apply & reload persistence, and tradeoff hints.
        {
            Game d(renderer,"");
            d.bike=STARTER_BIKE; d.crew=CREW_APEX; d.shopKind=1;
            d.styleBeginDraft();
            CHECK(!d.dynoDirty());
            // Preview short vs long gearing in live draft without mutating saved tuning.
            d.styleDraftTune.gearRatio=-1.f;
            d.styleDraftTune.suspStiff=0.5f;
            d.styleDraftTune.boostMap=2;
            d.styleDraftTune.exhaustMode=2;
            CHECK(d.dynoDirty()&&fabsf(d.tuningOf(STARTER_BIKE).gearRatio)<.01f);
            const BikeBench bShort=benchBike(STARTER_BIKE,d.styleDraftTune,d.crew);
            Tuning tLong=d.styleDraftTune; tLong.gearRatio=1.f;
            const BikeBench bLong=benchBike(STARTER_BIKE,tLong,d.crew);
            CHECK(bShort.sprint0100<bLong.sprint0100&&bShort.roll80>bLong.roll80&&bLong.topKmh>bShort.topKmh);
            // Cancel restores clean state with zero save mutation.
            d.styleCancelDraft();
            CHECK(!d.dynoDirty()&&fabsf(d.tuningOf(STARTER_BIKE).gearRatio)<.01f);
            // Apply in Performance Shop persists and survives save/reload.
            d.styleBeginDraft();
            d.styleDraftTune.gearRatio=.75f; d.styleDraftTune.suspStiff=-.5f;
            d.styleDraftTune.boostMap=0; d.styleDraftTune.exhaustMode=2;
            CHECK(d.dynoApplyDraft()&&!d.dynoDirty());
            CHECK(fabsf(d.tuningOf(STARTER_BIKE).gearRatio-.75f)<.01f&&d.tuningOf(STARTER_BIKE).boostMap==0);
            namespace fs=std::filesystem;
            const fs::path tmpDir=fs::temp_directory_path()/("hr-dyno-test-"+std::to_string(getpid()));
            fs::create_directories(tmpDir);
            const std::string sp=(tmpDir/"dyno.txt").string();
            d.save.file=sp; CHECK(d.save.store());
            Game d2(renderer,""); d2.save.load(sp);
            const Tuning rT=d2.tuningOf(STARTER_BIKE);
            CHECK(fabsf(rT.gearRatio-.75f)<.01f&&fabsf(rT.suspStiff+.5f)<.01f&&rT.boostMap==0&&rT.exhaustMode==2);
            fs::remove_all(tmpDir);
            // The old part "TURBO / NOS" became two: whoever paid for it keeps both, and is given them only once.
            Game d3(renderer,""); const std::string part="up_"+bikeList()[STARTER_BIKE].id+"_";
            d3.save.n.erase("parts"); d3.save.n[part+std::to_string(UP_TURBO)]=2; d3.splitParts();
            CHECK(d3.tuningOf(STARTER_BIKE).level[UP_TURBO]==2&&d3.tuningOf(STARTER_BIKE).level[UP_NOS]==2&&d3.tuningOf(STARTER_BIKE).level[UP_EXHAUST]==0);
            d3.save.n[part+std::to_string(UP_TURBO)]=3; d3.splitParts();
            CHECK(d3.tuningOf(STARTER_BIKE).level[UP_NOS]==2);
            // All 9 Performance/Dyno rows provide clear non-empty French tradeoff hints.
            for(int row=0;row<UP_COUNT+4;++row) CHECK(std::string(dynoRowHint(row,rT)).size()>20);
        }
    }
};
int main(){
    CareerTest::run();
    std::puts("OK: career, style, exhibition, GPS, garage and pause");
}
