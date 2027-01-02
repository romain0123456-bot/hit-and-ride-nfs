// The engine synth. Small explosions, pipes that echo them, a box that muffles them. Change the firing order and it is another bike.
#include "sound.h"
#include <cstdio>
#include <cstring>
#include "exhaust.h"
#include "bangs.h"
using namespace snd;
const EngineSpec& engineSpec(int b){ static const EngineSpec L[]={
    {3,{0,1/3.f,2/3.f,0},1350,11400,.62f,.46f,.60f,.80f,.50f,.55f},        // triple: evenly spaced, but in threes, hence the growl
    {4,{0,.25f,.5f,.75f},1450,14200,.52f,.40f,.85f,.60f,.42f,.30f},        // four cylinders: smooth, a scream at the top
    {2,{0,.4375f,0,0},880,5900,.95f,.34f,.55f,.22f,.12f,1.0f},             // V-twin: two beats close together, then a gap
    {2,{0,.375f,0,0},1100,8300,.78f,.38f,.55f,.40f,.22f,.80f},             // twin with a 270-degree crank
    {1,{0,0,0,0},1500,9400,.66f,.30f,.80f,.45f,.25f,.70f},
    {2,{0,.375f,0,0},1500,9400,.70f,.32f,.85f,.42f,.20f,.85f},            // 90-degree V-twin: recorded
    {2,{0,.4375f,0,0},850,5500,.95f,.34f,.55f,.22f,.12f,1.0f} };          // big touring V-twin: recorded too
    return L[std::clamp(b,0,6)]; }

// How a recording is played. base = the revs at which it idles, 0 = as many as the engine in the game.
// pace = how much of the change of revs is heard: the recordings end below the red line of the game (the old V-twin of the touring bike was only recorded up to 2400 a minute, and three times as fast it is no longer that engine).
// colour = how much is done to its sound with the throttle. hold = seconds the recording runs on by itself before another stretch takes over, 0 = a cycle or two
struct Played { const char*file; float base, pace, colour, hold; }; static const Played PLAYED[std::size(RECORDED)]={{"supermoto",0,1,1,0},{"bagger",0,.33f,0,0},{"triple",1200,.95f,.3f,.3f},{"four",1420,1,.4f,.3f},{"cruiser",830,.84f,.5f,.25f},{"scrambler",1420,.68f,.4f,.3f},{"single",1510,.60f,.4f,.3f}};
static std::atomic<const Voice*> VOICE[std::size(RECORDED)];          // read once, never freed: the sound thread may be using them
static int voiceOf(int bike){ for(int i=0;i<int(std::size(RECORDED));i++) if(RECORDED[i]==bike) return i; return -1; }
void loadVoices(const std::string&root){ bangBank.load(root+"/assets/moto/bangs.pcm"); hitBank.load(root+"/assets/moto/hits.pcm"); for(size_t i=0;i<std::size(RECORDED);i++) loadVoice(root+"/assets/moto/"+PLAYED[i].file+".voice",RECORDED[i]); }
bool loadVoice(const std::string&file,int bike){
    const int slot=voiceOf(bike); if(slot<0) return false; if(VOICE[slot]) return true;
    FILE*f=fopen(file.c_str(),"rb"); if(!f) return false;
    auto v=std::make_unique<Voice>(); char tag[4]; uint32_t n=0; bool ok=fread(tag,4,1,f)==1&&!memcmp(tag,"VOI",3)&&(tag[3]=='2'||tag[3]=='3')&&fread(&n,4,1,f)==1&&n>=1&&n<=32;
    for(uint32_t k=0;ok&&k<n;k++){
        const size_t words=tag[3]=='3'?3:2; uint32_t h[3]={}; ok=fread(h,4,words,f)==words&&h[2]<3&&h[0]>=4096&&h[0]<=4u<<20&&h[1]>=3&&v->cycle.size()+h[1]<=Voice::MOST; if(!ok) break;
        std::vector<float> m(h[1]); std::vector<int16_t> s(h[0]); ok=fread(m.data(),4,h[1],f)==h[1]&&fread(s.data(),2,h[0],f)==h[0]; const float from=float(v->d.size()); const int first=int(v->cycle.size());
        for(uint32_t i=0;ok&&i<h[1];i++){ const float len=i+1<h[1]?m[i+1]-m[i]:m[i]-m[i-1]; ok=len>150&&len<8000&&m[i]>=len&&m[i]+len<h[0]; v->cycle.push_back({from+m[i],len,i?m[i]-m[i-1]:len,i+1<h[1]?first+int(i)+1:-1,int(h[2])}); }
        for(int16_t x:s) v->d.push_back(x/32768.f); }
    fclose(f); if(!ok){ fprintf(stderr,"cannot use %s\n",file.c_str()); return false; }
    // Which cycle can take the place of which: compare the turn before the mark, where the two would be heard together
    const int c=int(v->cycle.size()), P=96; std::vector<float> low(v->d.size()); float a=0,b=0; for(size_t i=0;i<low.size();i++){ a+=(v->d[i]-a)*.16f; b+=(a-b)*.16f; low[i]=b; }
    v->like.assign(size_t(c)*c,-127);
    if(tag[3]=='2') for(int i=0;i<c;i++){ const auto&q=v->cycle[i]; const float step=q.len/P; float w[P], e=1e-9f; for(int p=0;p<P;p++){ w[p]=low[size_t(q.at-p*step)]; e+=w[p]*w[p]; }
        for(int j=0;j<c;j++){ const auto&z=v->cycle[j]; if(z.len>q.len*1.45f||z.len<q.len*.69f) continue; float s=0,g=1e-9f; for(int p=0;p<P;p++){ const float at=z.at-p*step; const float y=at>0?low[size_t(at)]:0; s+=w[p]*y; g+=y*y; } v->like[size_t(i)*c+j]=int8_t(lrintf(127*std::clamp(s/sqrtf(e*g),-1.f,1.f))); } }
    else {          // many cycles, several engine speeds: compare each over its own length, prepared once
        std::vector<float> w(size_t(c)*P); for(int i=0;i<c;i++){ const auto&q=v->cycle[i]; float e=1e-9f; for(int p=0;p<P;p++){ const float y=low[size_t(q.at-p*q.len/P)]; w[size_t(i)*P+p]=y; e+=y*y; } e=1/sqrtf(e); for(int p=0;p<P;p++) w[size_t(i)*P+p]*=e; }
        for(int i=0;i<c;i++) for(int j=i;j<c;j++){ const float a=v->cycle[i].len, b=v->cycle[j].len; if(b>a*1.45f||b<a*.69f) continue; float s=0; for(int p=0;p<P;p++) s+=w[size_t(i)*P+p]*w[size_t(j)*P+p]; v->like[size_t(i)*c+j]=v->like[size_t(j)*c+i]=int8_t(lrintf(127*std::clamp(s,-1.f,1.f))); } }
    const Played&how=PLAYED[slot]; v->base=how.base>0?how.base:engineSpec(bike).idle; v->pace=how.pace; v->colour=how.colour; v->hold=how.hold; VOICE[slot]=v.release(); return true; }
void Engine::set(int bike,uint32_t seed){ e=engineSpec(bike); kit=&exhaustKit(bike); chest.set(kit->chest,1.1f); bark.set(kit->bark,1.0f); fire=Dice(seed+91); grain=openGas=shutFor=0; pop=nullptr; voice=voiceOf(bike)>=0?VOICE[voiceOf(bike)].load():nullptr; cut=1; period=0; blend=1; here=there=run=0; std::fill(std::begin(used),std::end(used),0.f); shut.set(2200,.8f); closedTime=cutPhase=0; r=Dice(seed); smooth.set(7200); soft.set(4200); body.set(82+48*(1-e.depth),1.25f); intake.set(215+115*(1-e.depth),1.85f); edge.set(1350,0.85f); al.set(1500); tl.set(3100); for(int c=0;c<4;c++) hl[c].set(2600+r.n()*260); for(auto&b:bl) b.set(2100); gust.set(760);
    if(voice){ smooth.set(voice->colour>0?14000:20000); soft.set(voice->colour>0?9000:18000); } }          // a recording needs no rounding off
// Two turns of the crank lie between one mark and the next. The recording runs on past the first mark and fades into its run-up to the
// second, at its own pitch, so that the exhaust keeps its real resonance; only the distance between the marks follows the engine.
// As long as the speed fits, the cycles follow each other as they were recorded. Otherwise the best match takes over, one not heard lately.
float Engine::recorded(float revs,float gas,float tune,bool limiter){
    const auto&C=voice->cycle; const int n=int(C.size()); tune=std::clamp(tune,0.f,1.f); load+=(gas-load)*.0026f;
    const float hi=std::clamp((revs-e.idle)/(e.redline-e.idle),0.f,1.05f), colour=voice->colour, hold=voice->hold; revs=voice->base+(revs-e.idle)*(revs>e.idle?voice->pace:1);
    if(limiter){ cutPhase+=12.5f/SR; cutPhase-=floorf(cutPhase); } else cutPhase=0;
    closedTime=gas<.14f?std::min(.5f,closedTime+1.f/SR):0.f;          // a change of gear is over before it counts as a shut throttle
    turn+=revs/120/SR/(1+period);
    if(turn>=1||run==0){ if(turn>=1) turn-=1; here=there; const float want=Voice::RATE*120/std::max(revs,300.f); const int next=C[here].next; const float fade=hold>0?expf(-want/(2.7f*Voice::RATE)):.985f; for(int j=0;j<n;j++) used[j]*=fade; used[here]=1;
        const bool idling=want>Voice::RATE*120/(voice->base*1.233f); const int ahead=idling?40:hold>0?std::clamp(int(.1f*Voice::RATE/want),3,12):3; auto heard=[&](int j){ float m=0; for(int k=0;j>=0&&k<ahead;k++,j=C[j].next) m=std::max(m,used[j]); return m; };          // here or soon after
        const int pull=gas>.25f?1:closedTime>.15f&&!idling?2:0; auto wrong=[&](int j){ return pull&&C[j].gas&&C[j].gas!=pull; };          // the throttle was open when this was recorded, and now it is shut, or the other way round
        auto misfit=[&](int j){ return fabsf(logf(C[j].len/want)); }; const float free=hold>0?.05f:.16f, steep=hold>0?10:7;
        const bool stay=run>0&&next>=0&&misfit(next)<(idling?.28f:hold>0?.12f:.20f)&&(idling||run<2||r.u()>(hold>0?want/(hold*Voice::RATE)*(wrong(next)?3:1):.45f));
        if(stay){ there=next; blend=1; run++; }
        else { const int wish=next>=0?next:here; float top=-1e9f; there=wish;
            for(int j=0;j<n;j++){ if(j==here) continue; const float l=voice->like[size_t(wish)*n+j]/127.f, s=(l<-.9f?-.5f:l)-steep*std::max(0.f,misfit(j)-free)-1.3f*heard(j)-(wrong(j)?.8f:0)+(C[j].next>=0?.0f:-.3f)+.8f*r.u(); if(s>top){ top=s; there=j; } }
            blend=std::clamp(voice->like[size_t(wish)*n+there]/127.f,0.f,1.f); run=1; }
        period=std::clamp(C[there==next?here:there].len/want-1,-.16f,.16f)*std::clamp(1-hi*7,0.f,1.f); }          // idling, the engine lopes as it did in the recording
    const float len=Voice::RATE*120/std::max(revs,300.f)*(1+period), u=float(turn), s=sinf(u*1.5707963f), w=s*s;
    auto read=[&](float at){ const auto&d=voice->d; const int i=std::clamp(int(at),1,int(d.size())-3); const float f=std::clamp(at-i,0.f,1.f), a=d[i-1],b=d[i],c=d[i+1],z=d[i+2]; return b+.5f*f*(c-a+f*(2*a-5*b+4*c-z+f*(3*(b-c)+z-a))); };
    const float on=voice->hold>0?C[here].len:len, in=voice->hold>0?C[there].back:len;          // long stretches are played a little faster or slower instead, so that they run on without a seam
    float y=(read(C[here].at+u*on)*(1-w)+read(C[there].at-(1-u)*in)*w)/sqrtf(1-2*w*(1-w)*(1-blend));          // two strangers together are quieter than one
    cut+=((limiter&&cutPhase<.39f?.10f:1.f)-cut)*.012f; y*=cut;
    shut(y); edge(y); const float open=std::clamp(load*1.25f,0.f,1.f);          // throttle open: the exhaust gets its edge, most of all at high revs
    y=shut.lp+(y-shut.lp)*(1+colour*open*(.7f+2.6f*hi*hi))+edge.bp*(colour*open*(.35f+.65f*hi)+tune*(.20f+.55f*open));
    const float drive=.8f+colour*(.9f+.9f*load); y=tanhf(y*drive)/(drive*.86f);
    return soft(smooth(rumble(y)*(.33f+1.15f*load+.50f*hi))); }
// Another exhaust: the same engine, and in front of it a pipe of its own with a chest, a bark and an edge, louder with every stage.
// With the throttle shut the fuel that is left crackles in it. Nothing of this is heard with the exhaust the bike came with.
float Engine::through(float x,float revs,float gas,float line){
    const float hi=std::clamp((revs-e.idle)/(e.redline-e.idle),0.f,1.f), k=std::min(line/3,1.f);
    openGas+=(gas-openGas)*.0018f; shutFor=gas<.14f?std::min(1.f,shutFor+1/SR):0;
    if(shutFor>.10f&&hi>.16f&&fire.u()<kit->chatter*(2.5f+7.f*k)*(.3f+hi)/SR){ grain=.35f+.65f*fire.u(); pop=bangBank.pop(int(fire.u()*97)); popAt=0; popSpeed=fire.in(.85f,1.15f)*(.9f+.0002f*kit->bark); }
    float crackle;          // small pops of a real silencer; without the recording, noise
    if(pop){ crackle=bangBank.at(*pop,popAt)*grain*(.35f+.55f*k); popAt+=popSpeed; if(popAt>=pop->n) pop=nullptr; }
    else if(!bangBank.clip.empty()) crackle=0;
    else { grain*=.9935f; crackle=fire.n()*grain*(.10f+.16f*k); }
    chest(x+crackle); bark(x+1.6f*crackle);
    const float y=x+chest.bp*k*1.25f+bark.bp*k*(.45f+1.15f*openGas)*(.55f+.75f*hi)+snap(crackle)*.8f, drive=1+kit->rasp*k*(.5f+2.2f*openGas);
    return lerpf(x,tanhf(y*drive)/powf(drive,.52f),std::min(1.f,line))*(1+.035f*line); }
float Engine::tick(float revs,float gas,float tune,bool limiter,float line){
    const float x=bare(revs,gas,tune,limiter); return line>.002f?through(x,revs,gas,line):x; }
float Engine::bare(float revs,float gas,float tune,bool limiter){
    if(voice) return recorded(revs,gas,tune,limiter);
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
