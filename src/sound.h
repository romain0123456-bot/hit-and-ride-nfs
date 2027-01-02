// Everything the player hears: engines, wind, tyres, crashes, surroundings, music. Calculated 48,000 times a second.
#pragma once
#include "dsp.h"
#include "hits.h"
#include "moto_fx.h"
#include "music.h"
#include "race.h"
#include <atomic>
#include <memory>

// An engine is a row of small explosions pushed through pipes. Which bike you hear depends mostly on when each cylinder fires.
struct EngineSpec { int cyl; float fire[4]; float idle,redline; float pipe,muffler,bark,howl,whine,depth; };      // firing moments (0..1 of two turns), revs a minute, metres of pipe, tone
const EngineSpec& engineSpec(int bike);
// The engines of the bikes are not calculated but recorded: real motorcycles revved up and down, with a mark at the same moment of every working cycle (tools/engine_voice.py, bagger_voice.py, track_voice.py)
struct Voice { struct Cycle { float at=0, len=0, back=0; int next=-1, gas=0; }; std::vector<float> d; std::vector<Cycle> cycle; std::vector<int8_t> like; float base=0, pace=1, colour=1, hold=0; static constexpr int RATE=32000, MOST=2200; };          // back = length of the cycle before; gas: 0 any, 1 throttle open, 2 shut. like[a*n+b]: how well b can stand in for a, -127..127
constexpr int RECORDED[]={5,6,0,1,2,3,4}; bool loadVoice(const std::string&file,int bike); void loadVoices(const std::string&root);          // without its file an engine is calculated from its firing order

struct Engine {
    void set(int bike,uint32_t seed); float tick(float revs,float gas,float tune=0.f,bool limiter=false,float line=0.f);      // revs a minute, throttle (0..1), upgrade timbre (0=stock..1=stage3), stage of the exhaust (0..3, 0 = the one the bike came with)
private:
    float bare(float revs,float gas,float tune,bool limiter); float through(float x,float revs,float gas,float line); const ExhaustKit*kit=nullptr; snd::Filter chest,bark; snd::High1 snap{900}; snd::Dice fire{1}; float grain=0, openGas=0, shutFor=0, popAt=0, popSpeed=1; const BangBank::Clip*pop=nullptr;
    float recorded(float revs,float gas,float tune,bool limiter); const Voice*voice=nullptr; int here=0, there=0, run=0; float cut=1, period=0, blend=1, used[Voice::MOST]={}; snd::Filter shut; snd::High1 rumble{32};
    EngineSpec e{}; snd::Dice r{1}; double turn=0; float strength[4]={1,1,1,1}, hot[4]={}, closedTime=0, cutPhase=0, load=0, out1=0; int last[4]={-1,-1,-1,-1};
    snd::Delay head[4]={snd::Delay(1024),snd::Delay(1024),snd::Delay(1024),snd::Delay(1024)}, tail{2048}, box[3]={snd::Delay(1024),snd::Delay(1024),snd::Delay(1024)}, air{1024};
    snd::Low1 hl[4],tl,bl[3],soft,gust,al; snd::Filter body,intake,edge; snd::High1 dc{28}; snd::Low1 smooth{9000};
};

struct Heard { float revs=0,gas=0,gain=0,pan=0,far=0,tune=0,line=0; int bike=0; bool limiter=false; };          // one engine as heard from the camera
// The air round the helmet at speed: a roar, its buffeting and a hiss on top, a little different in each ear. It has its own dice, so nothing else changes
struct Rush { snd::Dice d{577}; int k=0; float v=0,high=0,toL=0,toR=0,gL=0,gR=0,slowL=0,slowR=0,bump=0,toBump=0;
    snd::Filter deep{70,.7f},roarL{300,.55f},roarR{300,.55f},airL{2600,.5f},airR{2600,.5f}; snd::Low1 gustL{.45f},gustR{.45f},flutL{7},flutR{7},shake{9}; snd::High1 floorL{30},floorR{30};
    void operator()(float wind,float&outL,float&outR); };
struct Scene {                                                               // what the picture tells the sound, 60 times a second
    Heard bike[6]; struct Pass { float gain=0,pan=0,rate=1,size=0; } car[3]; float siren=0,sirenPan=0,sirenRate=1;      // cars and the police, rate = pitch change because they move
    float wind=0,helmet=1,gravel=0,skid=0,roll=0,sea=0,hum=0,insects=0,rain=0,scrape=0,world=1,music=1,muffle=0;
    float brakePad=0,brakeSpd=0,frontLoad=0,wetRoad=0;
    float turboSpool=0,turboGain=0,tunnel=0,nosBoost=0;
    float breeze=0,surf=0,swell=0; };                                          // the real town only: wind on the heights, waves on the pebbles close by, the same sea heard from above
// Wind and waves. Their own dice, filters and clocks, so that a road without them sounds the same to the sample
struct OpenAir{ snd::Dice d{131}; int k=0,w=0;
    float u=1,len=5,peak=.7f,gust=0,pa=0,pb=.3f,aL=0,aR=0,tL=0,tR=0,toL=0,toR=0,wh=0,whTo=0,thump=0,thumpTo=0;
    snd::Filter l{400,.6f},r{400,.6f},lowL{75,.9f},lowR{82,.9f},pipe{1800,11}; snd::High1 hl{35},hr{35}; snd::Low1 sway{45},flL{220},flR{220};
    float t=0,per=7,size=1,side=0,fc=300,env=0,envTo=0,back=0,backTo=0,far=0,farTo=0,grL=0,grR=0,hitL=0,hitR=0;
    snd::Filter waveL{300,.6f},waveR{300,.6f},farL{320,.6f},farR{300,.6f},stoneL{2900,1.3f},stoneR{3500,1.3f};
    void wind(float breeze,float&outL,float&outR); void sea(float surf,float swell,float&outL,float&outR); };
struct Sound {
    enum { HIT=1, CLUNK, THUD, BEEP, GO, CLICK, CHIME, WHOOSH, HORN, SIREN, CRASH, SWISH, PICK, BLAST, BACKFIRE, BOV, UPSHIFT, DOWNSHIFT, KNOCK };
    ~Sound(){ stop(); collectSongs(); delete comingList.exchange(nullptr); }
    void collectSongs(){ delete retiredList.exchange(nullptr); }
    void start(); void stop();                                                // live through the loudspeakers
    void render(float*l,float*r,float*fxL,float*fxR,int n);                   // the next n samples; fx = the same without music
    void listen(const Race&g,simd_float3 eye,simd_float3 at,float dt,float world,float muffle,float music,bool cut,int only=-1,bool turboOn=false,bool inTunnel=false,bool rainOn=false);      // where the ear is, how loud the world is, how far away the music sounds; only = every other engine is off
    void play(int what,float power=1,float pan=0,int engine=0,float rpm=.75f,int mode=1);
    void impact(const Race&g,const Event&e,float near,float pan);                  // the bike hits something: what it was and how hard decide what is heard; near = 1 for the rider himself
    void knock(int kind,float power,float pan,float delay=0);                    // one recorded blow (hits.h)
    void song(std::shared_ptr<Tune> t); void songs(std::vector<std::shared_ptr<Tune>> list); void rewind(){ back=true; }
    std::atomic<float> musicOn{1}, fxOn{1}, beat{0}, songBpm{120};
private:
    void*live=nullptr; Scene slot[4]; std::atomic<int> newest{0}; struct Shot{ int what; float power,pan; int age; uint32_t seed; moto::Transient transient; const HitBank::Clip*clip=nullptr; float rate=1; }; Shot queue[32]; std::atomic<uint32_t> put{0},got{0}; std::vector<Shot> playing;
    struct Struck { float when=-10,power=0; } struck[64]; int turn[HIT_KINDS]={}; float slideAt=0;          // when each rider was last heard to hit something, and which sound of a kind comes next
    Rush rush;
    std::atomic<std::vector<std::shared_ptr<Tune>>*> comingList{nullptr},retiredList{nullptr}; std::vector<std::shared_ptr<Tune>> playlist; size_t trackIdx=0; std::shared_ptr<Tune> tune, prevTune; std::atomic<bool> back{false}; int at=0, prevAt=0; float fade=0, xfade=0, tuneStatic=0;
    float bangDuck=0; Engine eng[6]; Heard ear[6]; bool have[6]={}; Scene s; snd::Dice r{7}; snd::Filter wind1,wind2,gravel1,gravel2,sea1,skid1,skid2,pad1,pad2,scrub1,mufL,mufR,ins,rain1,rain2,turbo1,turbo2,jet{240,.84f},spray{2600,.76f},injection{2150,.84f},radioF; float dropE=0; snd::Low1 gusts{.7f},waves{.13f},roll1{260},farL[6],skidLfo{105.f},subL{135},subR{135}; float gustV=0,waveV=0,phIns=0,rotorPh=0,skidMod=0,prevTurbo=0,prevGas=0,bovCd=0,whistle=0,whistle2=0,waver=0,limit=1; snd::Hall room{.55f,.9f,4200}, tunHall{1.15f,2.05f,2850,3}; std::vector<float> lastDist,cutT; std::vector<int> lastGear; int who[6]={-1,-1,-1,-1,-1,-1}, cwho[3]={-1,-1,-1}; std::vector<float> lastCar; float lastCop=-1; Scene::Pass carS[3]; snd::Filter tyre[3],hum_[3],scr1,scr2,scr3; float carPh[3]={},sirPh=0,sirLfo=0,scrE=0; simd_float3 lastEye{}; bool ready=false; float musG=0,worG=0;
    OpenAir hill; float oneShot(Shot&h);
};
