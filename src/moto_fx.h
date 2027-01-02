#pragma once
#include "dsp.h"
#include "race.h"
#include "exhaust.h"
#include "bangs.h"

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
    const ExhaustKit* kit=nullptr; int stage=0; float phase=0, spark=0;
    const BangBank::Clip* clip=nullptr; float speed=1;          // a recorded bang, and how fast it is played
    // mode: the stage of the exhaust for a bang, of the turbo for its valve. line = the exhaust that bangs, none for anything else. small = a crackle, not a bang
    void set(Cue which,float depth,float rpm,int mode,uint32_t seed,const ExhaustKit* line=nullptr,bool small=false){
        kit=which==Cue::Pop?line:nullptr; stage=std::clamp(mode,0,3); phase=spark=0; clip=nullptr;
        cue=which;
        noise=snd::Dice(seed);
        pitch=(1.12f-.31f*depth+.10f*rpm)*noise.in(.95f,1.05f);
        decay=(.78f+.45f*depth)*noise.in(.9f,1.08f);
        drive=(mode==0?.50f:mode==1?.88f:1.04f)*(.66f+.34f*rpm);
        if(kit){
            clip=small?bangBank.pop(int(noise.u()*97)):bangBank.bang(int(kit-&exhaustKit(0)),int(noise.u()*4)); speed=noise.in(.93f,1.07f)*(small?.9f+.0002f*kit->bark:1.04f-.02f*stage);
            pitch=noise.in(.90f,1.12f)*(1.06f-.05f*stage); decay=kit->ring*noise.in(.85f,1.15f); drive=(.85f+.45f*stage)*(.75f+.25f*rpm);
            body.set(kit->bang*2.1f*pitch,1.6f); pipe.set(kit->bark*pitch,1.3f); grit.set(3000,.7f);
        }else if(cue==Cue::Pop){
            body.set(124*pitch,3.8f); pipe.set(328*pitch,2.1f); grit.set(1520*pitch,.76f);
        }else if(cue==Cue::ShiftUp || cue==Cue::ShiftDown){
            float f=pitch*(cue==Cue::ShiftUp?1.f:.82f);
            body.set(215*f,3.4f); pipe.set(551*f,2.9f); grit.set(1760*f,.9f);
        }else{
            body.set(390*pitch,.95f); pipe.set((cue==Cue::Valve?1650:990)*pitch,1.12f);
            grit.set(cue==Cue::Valve&&stage>0?3000:3800*pitch,.65f);
        }
    }
    float duration() const {
        if(clip) return clip->n/(speed*snd::SR);
        if(kit) return .10f+.30f*decay;
        if(cue==Cue::Valve&&stage>0) return .24f+.13f*stage;
        return cue==Cue::Pop?.17f:cue==Cue::Valve?.24f:cue==Cue::Injection?.14f:.084f;
    }
    float tick(float t){
        if(t>=duration()) return 0;
        const float u=t/decay, n=noise.n();
        const float edge=std::min(1.f,(duration()-t)*160.f);
        if(clip) return edge*bangBank.at(*clip,t*snd::SR*speed)*(stage<3?expf(-t/(stage<2?.055f:.11f)):1.f)*(.70f+.10f*stage);          // the first stage is short and dry, the last one rolls away
        if(kit){
            // The charge goes off in the pipe: a blow whose pitch falls, a crack, then burning gas that sputters while the pipe rings.
            const float f=kit->bang*pitch*(1+1.9f*expf(-t/.011f)); phase+=f/snd::SR; phase-=floorf(phase);
            if(noise.u()<.0016f) spark=.5f+.8f*noise.u(); spark*=.9955f;
            const float boom=sinf(snd::TURN*phase)*std::min(1.f,t/.0006f)*expf(-t/(.050f*decay)), crack=n*std::min(1.f,t/.0003f)*expf(-t/.0032f), gas=n*(.35f+spark)*std::min(1.f,t/.002f)*expf(-t/(.060f*decay));
            body(gas+.8f*crack); pipe(gas+1.4f*crack); grit(crack+.25f*gas);
            return edge*tanhf((1.15f*boom+1.5f*body.bp+.95f*pipe.bp+.24f*grit.hp)*drive)*(.50f+.13f*stage);
        }
        if(cue==Cue::Valve&&stage>0){
            // The pressure has nowhere to go: a hiss that sinks, and with a big turbo the chatter of the blades
            if(spark--<=0){ spark=15; const float fc=1100+2300*expf(-t/(.10f+.035f*stage)); body.set(fc,1.5f); pipe.set(fc*1.7f,1.2f); }
            phase+=(25.f-20.f*t)/snd::SR; phase-=floorf(phase); const float beat=.5f+.5f*sinf(snd::TURN*phase), chop=stage<2?0.f:stage==2?.45f:.85f;
            const float a=std::min(1.f,t/.004f)*expf(-t/(.075f+.035f*stage))*(1-chop*beat*beat);
            body(n); pipe(n);
            grit(body.bp+.30f*pipe.bp);
            return edge*a*grit.lp*(.40f+.04f*stage);
        }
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
