// The engine synth. Small explosions, pipes that echo them, a box that muffles them. Change the firing order and it is another bike.
#include "sound.h"
using namespace snd;
const EngineSpec& engineSpec(int b){ static const EngineSpec L[]={
    {3,{0,1/3.f,2/3.f,0},1350,11400,.62f,.46f,.60f,.80f,.50f,.55f},        // triple: evenly spaced, but in threes, hence the growl
    {4,{0,.25f,.5f,.75f},1450,14200,.52f,.40f,.85f,.60f,.42f,.30f},        // four cylinders: smooth, a scream at the top
    {2,{0,.4375f,0,0},880,5900,.95f,.34f,.55f,.22f,.12f,1.0f},             // V-twin: two beats close together, then a gap
    {2,{0,.375f,0,0},1100,8300,.78f,.38f,.55f,.40f,.22f,.80f},             // twin with a 270-degree crank
    {1,{0,0,0,0},1500,9400,.66f,.30f,.80f,.45f,.25f,.70f} }; return L[std::clamp(b,0,4)]; }
void Engine::set(int bike,uint32_t seed){ e=engineSpec(bike); closedTime=cutPhase=0; r=Dice(seed); smooth.set(7200); soft.set(4200); body.set(82+48*(1-e.depth),1.25f); intake.set(215+115*(1-e.depth),1.85f); edge.set(1350,0.85f); al.set(1500); tl.set(3100); for(int c=0;c<4;c++) hl[c].set(2600+r.n()*260); for(auto&b:bl) b.set(2100); gust.set(760); }
float Engine::tick(float revs,float gas,float tune,bool limiter){
    // Cut whole combustion events in groups. The pipe still rings out
    // between firings, so there is no hard gate on the speaker signal.
    if(limiter){
        cutPhase+=(10.f+1.35f*e.cyl)/SR;
        cutPhase-=floorf(cutPhase);
    }else cutPhase=0;
    const bool skipIgnition=limiter&&cutPhase<.39f;
    tune=std::clamp(tune,0.f,1.f);
    load+=(gas-load)*.0026f; turn+=revs/120/SR; if(turn>=1) turn-=1; const float hi=std::clamp((revs-e.idle)/(e.redline-e.idle),0.f,1.05f); float sum=0, breath=0, hiss=r.n();
    // A quickshifter interrupts combustion for 55–110 ms. Do not treat
    // this as closed-throttle overrun, especially at high firing rates.
    closedTime=gas<.14f?std::min(.5f,closedTime+1.f/SR):0.f;
    const bool decel=closedTime>.145f && hi>.22f;
    const float burbleP=(1.1f+2.f*tune)*120.f/std::max(120.f,revs*e.cyl);
    for(int c=0;c<e.cyl;c++){ float p=float(turn)-e.fire[c]; if(p<0) p+=1; int k=p<.5f; if(k&&!last[c]){            // this cylinder fires now; no two explosions are quite the same
            float uneven=.06f+.18f*(1-load)*(1-hi*.55f); strength[c]=1+uneven*r.n()+(c==1?-.07f:c==2?.05f:0); hot[c]=0;
            // Natural off-throttle exhaust overrun burble (throaty low pops, richer with upgraded exhaust)
            if(decel&&r.u()<burbleP){ strength[c]*=1.18f+.27f*r.u(); hot[c]=.46f; }
            if(skipIgnition) strength[c]=.04f; } last[c]=k;
        float x=p*720, open=x/(15+8*hi), blow=x<250?open*expf(1-open):0, push=x<225?sinf(x/225*3.14159f):0;
        // Richer asymmetric combustion pulse + chesty fundamental exhaust push
        float puff=strength[c]*(blow*(.34f+.66f*load)+push*(.28f+.18f*load+.16f*hot[c]));
        puff+=al(hiss)*(blow*.65f+push*.45f)*(.045f+.055f*load+.28f*hot[c])*strength[c];
        float L=2*(e.pipe*(1+.032f*(c-1)))/520*SR; float y=puff-hl[c](head[c].at(L))*.42f; head[c].put(y); sum+=y;
        float q=p+.5f; if(q>=1) q-=1; breath+=q*720<240?sinf(q*720/240*3.14159f):0; }
    sum*=1.18f/sqrtf(float(e.cyl)); sum+=out1; float y=0; static const float LEN[3]={.21f,.34f,.51f};
    const float mufFb=.40f*(1.f-.18f*tune);
    for(int i=0;i<3;i++){ float b=sum*.52f-bl[i](box[i].at(LEN[i]*(.65f+e.muffler)*2/420*SR))*mufFb; box[i].put(b); y+=b*(i==1?-.72f:1.f); }      // three-chamber acoustic muffler
    float t=tl(tail.at(.46f/420*2*SR)); tail.put(y-t*.34f); y-=t*.34f; y=dc(y); body(y); edge(y);
    // Warm asymmetric tube/exhaust saturation + deep chest resonance + evolving header bark with upgrades
    const float baseDrive=.85f+1.45f*load*(.52f+hi*.9f);
    const float drive=baseDrive*(1.f+.22f*tune);
    float chest=body.bp*(.78f+1.05f*e.depth)*(1-.22f*hi)+body.lp*(.34f+.42f*e.depth)*(1-.30f*hi);
    float bark=edge.bp*(.16f+e.bark*.72f*load*(.35f+hi));
    y=y*.68f+chest+bark;
    y=tanhf(y*drive+.08f*y*y)/sqrtf(baseDrive);
    // Open race-pipe high-mid header presence added post-saturation so all 5 engine layouts gain audible Stage 1-3 character
    y+=edge.bp*tune*(.24f+.36f*e.bark)*load*(.35f+hi);
    // Deep airbox intake induction roar under throttle (opens up with Stage 1-3 engine/turbo)
    float howl=breath*(.42f+.58f*load)+al(hiss)*.36f*breath; intake(howl);
    float in=(intake.bp*.85f+intake.lp*.35f)*e.howl*(1.f+.45f*tune)*load*(.30f+1.05f*hi);
    // Subtle authentic primary gear / cam-chain mechanical texture (no piercing sine whine)
    float mesh=sinf(TURN*float(fmod(turn*2*23,1.)))*.45f+sinf(TURN*float(fmod(turn*2*31,1.)))*.28f;
    float gear=mesh*e.whine*.012f*(.20f+hi*hi*1.1f)+al(hiss)*breath*.007f*(.35f+hi);
    return soft(smooth(y*(.54f+.30f*load+.24f*hi)+in*.58f))+gear; }
