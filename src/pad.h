// Game controllers: Xbox (and everything that behaves like one), DualShock 4 and DualSense, by cable or Bluetooth. win/pad.cpp and src/pad.mm do the talking.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "feel.h"
enum PadKind { NO_PAD, XBOX, DUALSHOCK, DUALSENSE };
enum PadButton : uint32_t { PAD_A=1, PAD_B=2, PAD_X=4, PAD_Y=8, PAD_L1=16, PAD_R1=32, PAD_BACK=64, PAD_START=128, PAD_UP=256, PAD_DOWN=512, PAD_LEFT=1024, PAD_RIGHT=2048 };      // on a PlayStation controller A B X Y are cross, circle, square, triangle
struct PadState { int kind=NO_PAD; float x=0,y=0,rx=0,ry=0,l2=0,r2=0; uint32_t down=0; };          // left & right sticks: right and up are positive; the two triggers 0..1
void padStart(); void padStop(); PadState padRead();          // all controllers together; kind = the one that was used last
void padShake(float big,float small);                         // 0..1, for controllers with motors: Xbox and DualShock 4
void padFeel(const Hands&f,const std::vector<Thump>&blows,float shifted);      // for a DualSense: touch, triggers, light

// a controller speaks to the game as if somebody pressed keys; only the steering, the throttle and the brake are finer than that. here = our window is in front
template<class Game,class Keys> void padApplyState(Game&G,Keys&k,const PadState&p,double now,uint32_t&was,double&again,bool&held){
    enum { LEFT=123, RIGHT=124, DOWN=125, UP=126, ENTER=36, ESC=53, SPACE=49, SHIFT_UP=7, SHIFT_DN=6, NITRO=45, VIEW=8, BACK=15, AGAIN=9, RAD_PREV=38, RAD_NEXT=40, CHAL=4, LIGHT=17, TAB=48, BUY=11 };
    if(p.kind) k.pad=p.kind;
    const uint32_t hit=p.down&~was; was=p.down; const bool ride=G.page==Game::RIDE&&G.panel==Game::NOTHING; auto key=[&](uint32_t b,int c){ if(hit&b) k.pressed.push_back(c); };
    k.steer=ride?std::clamp(p.x,-1.f,1.f):0; k.gas=ride?p.r2:0; k.brake=ride?p.l2:0;
    k.rearBrake=ride&&(p.down&PAD_B)?1.f:0.f; k.clutch=ride&&(p.down&PAD_L1)?1.f:0.f;
    k.weight=ride?std::copysign(std::clamp((std::fabs(p.y)-.42f)/.50f,0.f,1.f),p.y):0.f;          // the left stick pushed forward or pulled back: his weight. A wide dead zone, so that steering never moves him
    k.camX=(G.page==Game::SHED||ride)?std::clamp(p.rx,-1.f,1.f):0.f;          // the right stick turns the camera round the bike, in the saddle as on the bike page
    k.camY=(G.page==Game::SHED||ride)?std::clamp(p.ry,-1.f,1.f):0.f;
    k.camZoom=(G.page==Game::SHED)?(p.r2-p.l2):0.f;
    if(ride){
        key(PAD_A,NITRO); key(PAD_Y,VIEW); key(PAD_BACK,TAB); key(PAD_DOWN,BACK); key(PAD_START,ESC);
        key(PAD_R1,SHIFT_UP); key(PAD_X,SHIFT_DN);
        key(PAD_LEFT,RAD_PREV); key(PAD_RIGHT,RAD_NEXT); key(PAD_UP,CHAL);
        held=true; again=now+.38; return;
    }
    key(PAD_A,ENTER); key(PAD_Y,AGAIN); key(PAD_B,ESC); key(PAD_L1,RAD_PREV); key(PAD_R1,RAD_NEXT);
    if(G.panel==Game::WORLDMAP){ key(PAD_BACK,TAB); key(PAD_X,VIEW); }
    else if(G.panel==Game::FREERIDE){ key(PAD_START,SPACE); }
    else if(G.page==Game::HOME&&G.panel==Game::NOTHING){ key(PAD_BACK,TAB); key(PAD_X,BUY); key(PAD_START,ENTER); }
    if(G.page==Game::SHED){ key(PAD_X,BACK); key(PAD_Y,VIEW); key(PAD_BACK,LIGHT); key(PAD_START,BUY); }
    if(G.page==Game::PAUSED){ key(PAD_START,ESC); key(PAD_BACK,TAB); }
    else if(G.page==Game::RESULT){ key(PAD_START,ENTER); }
    if(G.typing&&hit&PAD_X) k.typed+=char(8);
    const int to=p.down&PAD_LEFT||p.x<-.55f?LEFT:p.down&PAD_RIGHT||p.x>.55f?RIGHT:p.down&PAD_UP||p.y>.55f?UP:p.down&PAD_DOWN||p.y<-.55f?DOWN:-1; if(to<0) held=false; else if(!held||now>again){ k.pressed.push_back(to); again=now+(held?.15:.38); held=true; }
}
template<class Game,class Keys> void padToKeys(Game&G,Keys&k,double now,bool here){
    static uint32_t was=0; static double again=0; static bool held=false;
    const PadState p=here?padRead():PadState{};
    const float power=std::clamp(G.setting("haptic",3),0.f,4.f)*.333f; padShake(std::min(1.f,G.shake[0]*power),std::min(1.f,G.shake[1]*power));
    padApplyState(G,k,p,now,was,again,held);
}
template<class Game> void padToHands(Game&G,float dt,bool here){ Hands h=G.feel(dt); if(!here){ h.on=false; h.slide=0; G.thumps.clear(); } padFeel(h,G.thumps,G.shifted); G.thumps.clear(); }
