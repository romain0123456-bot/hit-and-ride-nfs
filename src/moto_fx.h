#pragma once
#include "dsp.h"
#include "race.h"

// Contact channels are independent: disc pressure alone is not tyre slip.
struct TyreMix {
    float pad=0, load=0, slip=0, speed=0;
};
inline TyreMix tyreMix(const Race& race,const Body& b){
    if(b.state!=RIDING || b.air) return {};
    auto unit=[](float x){ return std::clamp(x,0.f,1.f); };
    const float v=fabsf(b.speed), front=1-unit(race.wheelie/.06f);
    const float rear=1-unit(race.stoppie/.06f), road=1-unit(b.off);
    float fb=unit(race.frontBrakeNow), rb=unit(race.rearBrakeNow);
    if(fb+rb<.001f) fb=unit(b.brake);
    const float slide=std::max(race.rearSlide,race.powerSlide);
    const float spin=unit(race.burnout);
    return {
        unit(fb*front+.57f*rb*rear)*unit((v-.35f)/5.f),
        unit((fb-.23f)/.77f)*front*unit((v-2)/17)*road,
        std::max(unit((slide-.045f)/.85f)*unit((v-2)/10),spin)*rear*road,
        std::max(std::min(v/55,1.2f),spin*.85f)
    };
}

namespace moto {
enum class Cue { ShiftUp, ShiftDown, Pop, Valve, Injection };
// One small, independent resonator bank per transient. Configure on the
// game thread. No allocation, filter design or random scheduling in tick().
struct Transient {
    snd::Filter body, pipe, grit;
    snd::Dice noise;
    float pitch=1, decay=1, drive=1;
    Cue cue=Cue::Pop;
    void set(Cue which,float depth,float rpm,int mode,uint32_t seed){
        cue=which;
        noise=snd::Dice(seed);
        pitch=(1.12f-.31f*depth+.10f*rpm)*noise.in(.95f,1.05f);
        decay=(.78f+.45f*depth)*noise.in(.9f,1.08f);
        drive=(mode==0?.50f:mode==1?.88f:1.04f)*(.66f+.34f*rpm);
        if(cue==Cue::Pop){
            body.set(124*pitch,3.8f); pipe.set(328*pitch,2.1f); grit.set(1520*pitch,.76f);
        }else if(cue==Cue::ShiftUp || cue==Cue::ShiftDown){
            float f=pitch*(cue==Cue::ShiftUp?1.f:.82f);
            body.set(215*f,3.4f); pipe.set(551*f,2.9f); grit.set(1760*f,.9f);
        }else{
            body.set(390*pitch,.95f); pipe.set((cue==Cue::Valve?1650:990)*pitch,1.12f);
            grit.set(3800*pitch,.65f);
        }
    }
    float duration() const {
        return cue==Cue::Pop?.17f:cue==Cue::Valve?.24f:cue==Cue::Injection?.14f:.084f;
    }
    float tick(float t){
        if(t>=duration()) return 0;
        const float u=t/decay, n=noise.n();
        const float edge=std::min(1.f,(duration()-t)*160.f);
        if(cue==Cue::Valve || cue==Cue::Injection){
            float a=std::min(1.f,t*190)*expf(-u*(cue==Cue::Valve?18:33));
            body(n); pipe(n); grit(n);
            return edge*a*(body.bp*.30f+pipe.bp*.41f+grit.bp*.085f);
        }
        // A short positive pressure front excites the exhaust. Gear dogs
        // have two contacts, selector take-up then engagement under load.
        bool pop=cue==Cue::Pop;
        float hit=u*(pop?810:1450);
        float pulse=hit*expf(1-hit);
        if(!pop){
            float engage=std::max(0.f,u-.012f)*1200;
            pulse=.56f*pulse+engage*expf(1-engage);
        }
        float air=n*std::min(1.f,t*2400.f)*expf(-u*(pop?73:155));
        body(pulse+.23f*air); pipe(.5f*pulse+air); grit(air);
        float x=body.bp*.89f+pipe.bp*.42f+grit.bp*(pop?.38f:.24f);
        return edge*tanhf(x)*(pop?.57f*drive:.32f);
    }
};
}
