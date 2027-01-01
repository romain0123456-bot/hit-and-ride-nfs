#ifdef __APPLE__
#import <AVFoundation/AVFoundation.h>
#elif defined(__linux__)
#include <cstring>
#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>
#endif
#include "sound.h"
#include "math.h"
using namespace snd;

// ================================================================ from the picture to the ear (60 times a second, game thread)
void Sound::listen(const Race&g,simd_float3 eye,simd_float3 at,float dt,float world,float muffle,float music,bool cut,int only,bool turboOn,bool inTunnel,bool rainOn){
    Scene n; n.world=world; n.muffle=muffle; n.music=music; const int R=int(g.b.size()); if(int(lastDist.size())!=R){ lastDist.assign(R,-1); cutT.assign(R,0); lastGear.assign(R,1); for(int&w:who) w=-1; } float3 f=normalize(at-eye), right=normalize(cross(v3(0,1,0),f)); std::vector<std::pair<float,int>> near; std::vector<Heard> h(R);
    bool upshift0=false;
    for(int i=0;i<R;i++){ const Body&b=g.b[i]; if(b.state==AWAY||(only>=0&&i!=only)){ lastDist[i]=-1; h[i]={}; near.push_back({0,i}); continue; } float3 to=v3(b.x,b.y+.6f,b.z)-eye; float d=length(to), vr=cut||lastDist[i]<0||dt<=0?0:std::clamp((d-lastDist[i])/dt,-95.f,95.f); lastDist[i]=d; if(b.gear!=lastGear[i]){ if(b.gear>lastGear[i]){ cutT[i]=transmission(bikeList()[b.bike].engine).shiftTime; if(i==0) upshift0=true; } play(CLUNK,.5f/(1+d*.25f)); lastGear[i]=b.gear; } cutT[i]-=dt; const int en=bikeList()[b.bike].engine; Heard&q=h[i]; q.bike=en; q.far=d; q.gain=1.25f/(1+d*.17f)*(d>260?std::max(0.f,1-(d-260)/90):1);
        q.revs=bikeRpm(b.bike,b.rpm)*343/(343+vr); q.gas=cutT[i]>0?0:b.throttle; q.pan=std::clamp(dot(to,right)/std::max(d,2.f)*std::min(1.f,d/6),-1.f,1.f)*.85f;
        q.tune=(i==0||only==i)?std::clamp(g.playerTune.level[UP_ENGINE]*.22f+g.playerTune.level[UP_TURBO]*.12f+g.playerTune.exhaustMode*.12f,0.f,1.f):0.f;
        near.push_back({-q.gain,i}); }
    std::sort(near.begin(),near.end()); int most=std::min(R,6); for(int&w:who){ bool keep=false; for(int k=0;k<most;k++) keep|=near[k].second==w; if(!keep) w=-1; } for(int k=0;k<most;k++){ int i=near[k].second; bool have=false; for(int w:who) have|=w==i; if(!have) for(int&w:who) if(w<0){ w=i; break; } } for(int k=0;k<6;k++) if(who[k]>=0) n.bike[k]=h[who[k]];
    float ve=cut||dt<=0?0:length(eye-lastEye)/dt; lastEye=eye; if(ve>130) ve=0; n.wind=std::clamp(ve/62,0.f,1.35f);
    if(R){
        const Body&b=g.b[0]; float nr=1/(1+lastDist[0]*.12f), v=fabsf(b.speed);
        const float fb=std::max(g.frontBrakeNow,b.brake*.85f), rb=g.rearBrakeNow;
        n.roll=std::min(1.2f,v/60)*nr; n.gravel=b.off*std::min(1.f,v/14)*nr*1.5f;
        n.brakePad=std::clamp(fb+rb*.65f,0.f,1.2f)*std::clamp((v-.7f)/4.5f,0.f,1.f)*nr;
        n.brakeSpd=std::max(std::clamp(v/55.f,0.f,1.2f), g.burnout>.03f?(.22f+.62f*g.burnout):0.f);
        n.frontLoad=std::clamp((fb-.32f)/.68f,0.f,1.f)*std::clamp((v-4.5f)/14.f,0.f,1.f)*nr*(1-b.off);
        const float slideAmt=std::max(std::max(g.rearSlide,g.powerSlide), std::clamp((fb-.88f)*4.f,0.f,.45f)*std::clamp((v-14.f)/16.f,0.f,1.f));
        const float movingSkid=std::clamp(slideAmt,0.f,1.f)*std::clamp((v-4.f)/9.f,0.f,1.f)*nr*(1-b.off);
        const float burnSkid=std::clamp(g.burnout*.96f,0.f,1.f)*nr*(1-b.off);
        n.skid=std::max(movingSkid,burnSkid);
        n.wetRoad=rainOn?0.95f:(g.trk?std::clamp(g.trk->def.wet,0.f,1.f):0.f);
        // Phase 2+5 Adaptive Audio: Turbo Spool (scaled by Dyno boostMap + Anti-Lag hold) + Blow-Off Valve (BOV) + Tunnel Acoustics
        bovCd=std::max(0.f,bovCd-std::max(dt,0.f));
        if(turboOn&&b.state==RIDING){
            const float bmMul=(g.playerTune.boostMap==2)?1.22f:(g.playerTune.boostMap==0?.78f:1.f);
            const float alsHold=(g.playerTune.exhaustMode==2&&g.alsBoost>0.f)?.68f:0.f;
            const float targetSpool=std::min(1.2f,std::max(alsHold,std::clamp((b.rpm-.28f)/.72f,0.f,1.f)*(.22f+.78f*b.throttle)*bmMul)*nr);
            prevTurbo+=(targetSpool-prevTurbo)*std::min(1.f,std::max(dt,0.016f)*6.5f);
            n.turboSpool=prevTurbo;
            const bool liftOff=(prevGas>.52f&&b.throttle<.18f);
            if((liftOff||upshift0)&&prevTurbo>.38f&&bovCd<=0.f){
                play(BOV,std::clamp(prevTurbo*1.15f,.38f,1.f),0.f);
                bovCd=.36f;
                prevTurbo*=(g.playerTune.exhaustMode==2?.72f:.35f);
            }
            prevGas=b.throttle;
        } else { prevTurbo*=.85f; n.turboSpool=0.f; prevGas=b.throttle; }
        n.nosBoost=(b.state==RIDING&&b.nitro>.01f)?std::min(1.f,b.nitro*2.4f)*nr:0.f;
        n.tunnel=(inTunnel||(g.trk&&g.trk->roofed(b.s)))?1.f:0.f;
    }
    // metal on tarmac, passing cars, the police
    for(int i=0;i<R;i++){ const Body&b=g.b[i]; if(b.state==FALL||b.state==LIE){ float d=length(v3(b.x,b.y,b.z)-eye); n.scrape+=std::min(1.f,b.speed/24)*(1-.6f*b.off)/(1+d*.10f); } }
    const int C=int(g.car.size()); if(int(lastCar.size())!=C){ lastCar.assign(C,-1); for(int&w:cwho) w=-1; } std::vector<std::pair<float,int>> nc; std::vector<Scene::Pass> cp(C); for(int i=0;i<C;i++){ const Car&c=g.car[i]; if(c.hint<0&&fabsf(c.x)>1e5f){ lastCar[i]=-1; continue; } float3 to=v3(c.x,c.y+.7f,c.z)-eye; float d=length(to), vr=cut||lastCar[i]<0||dt<=0?0:std::clamp((d-lastCar[i])/dt,-95.f,95.f); lastCar[i]=d; auto&q=cp[i]; q.gain=(.25f+std::min(1.f,c.v/16))*1.6f/(1+d*.22f+d*d*.004f); q.rate=343/(343+vr)*(.75f+c.v*.018f); q.pan=std::clamp(dot(to,right)/std::max(d,2.f)*std::min(1.f,d/5),-1.f,1.f)*.9f; q.size=c.model<carList().size()&&carList()[c.model].len>6?1:0; if(d<120) nc.push_back({d,i}); } std::sort(nc.begin(),nc.end());
    { int m=std::min<int>(3,int(nc.size())); for(int&w:cwho){ bool keep=false; for(int k=0;k<m;k++) keep|=nc[k].second==w; if(!keep) w=-1; } for(int k=0;k<m;k++){ bool have=false; for(int w:cwho) have|=w==nc[k].second; if(!have) for(int&w:cwho) if(w<0){ w=nc[k].second; break; } } for(int k=0;k<3;k++) if(cwho[k]>=0) n.car[k]=cp[cwho[k]]; }
    if(const int unit=g.closestPatrol(); unit>=0){ const Body&b=g.b[unit]; float3 to=v3(b.x,b.y+1,b.z)-eye; float d=length(to), vr=cut||lastCop<0||dt<=0?0:std::clamp((d-lastCop)/dt,-70.f,70.f); lastCop=d; n.siren=1.15f/(1+d*.045f)*(b.state==RIDING?1:.5f); n.sirenRate=343/(343+vr); n.sirenPan=std::clamp(dot(to,right)/std::max(d,2.f)*std::min(1.f,d/6),-1.f,1.f)*.8f; } else lastCop=-1;
    int bio=g.trk?g.trk->def.biome:0; bool wetRain=rainOn||(g.trk&&bio==3&&g.trk->def.wet>.7f);
    const float citySea=(bio==3&&R)?(.62f*sstep(-290.f,-430.f,g.b[0].z)*(1.f-n.tunnel)):0.f;
    n.sea=bio==0?.7f:citySea; n.insects=bio==0?.5f:bio==1?.8f:0; n.hum=bio==3?1:0; n.rain=wetRain?(n.tunnel>.5f?.15f:1):0; int k=(newest.load()+1)&3; slot[k]=n; newest.store(k,std::memory_order_release); }
void Sound::play(int what,float power,float pan){ uint32_t k=put.load(); if(k-got>=30) return; queue[k&31]={what,power,pan,0,k*7919+13}; put.store(k+1,std::memory_order_release); }
void Sound::song(std::shared_ptr<Tune> t){
    std::vector<std::shared_ptr<Tune>> list;
    if(t&&t->len()>0) list.push_back(std::move(t));
    songs(std::move(list));
}
void Sound::songs(std::vector<std::shared_ptr<Tune>> list){
    if(!list.empty()&&list[0]) songBpm=list[0]->bpm;
    auto*p=new std::vector<std::shared_ptr<Tune>>(std::move(list));
    if(auto*o=comingList.exchange(p)) delete o;
}

// ================================================================ single sounds
float Sound::oneShot(Shot&h){
    float t=h.age++/SR; Dice d(h.seed); float v1=d.in(.92f,1.08f), n=r.n(); auto tone=[&](float f,float tau){ return sinf(TURN*f*t)*expf(-t/tau); }; auto over=[&](float s){ if(t>s) h.what=0; };
    switch(h.what){
        case HIT: { static const float F[8]={310,523,790,1210,1730,2480,3390,4720}, T[8]={.34f,.27f,.21f,.16f,.11f,.08f,.06f,.045f}, A[8]={.5f,.7f,.9f,1,.8f,.6f,.5f,.35f}; float x=0; for(int i=0;i<8;i++) x+=A[i]*tone(F[i]*v1*(1+.03f*i*(v1-1)),T[i]); over(1.4f); return (x*.20f+n*expf(-t/.012f)*.7f+tone(72,.06f)*.9f)*(.25f+.75f*h.power); }
        case CLUNK: over(.12f); return (tone(190*v1,.012f)*.5f+tone(1150*v1,.004f)*.4f+n*expf(-t/.003f)*.25f)*h.power;
        case THUD: over(.6f); return (tone(64*v1*(1+.6f*expf(-t/.03f)),.10f)*1.1f+n*expf(-t/.03f)*.35f+n*expf(-t/.14f)*.10f)*h.power;
        case PUNCH: over(.4f); return (tone(118*v1*(1+1.2f*expf(-t/.012f)),.045f)*1.0f+n*expf(-t/.010f)*.8f+n*expf(-t/.05f)*.18f)*h.power;
        case CLUB: over(.5f); return (tone(410*v1,.030f)*.8f+tone(930*v1,.018f)*.5f+tone(96*v1*(1+expf(-t/.012f)),.05f)*1.0f+n*expf(-t/.006f)*.9f+n*expf(-t/.05f)*.12f)*h.power;
        case CHAINHIT: { over(.8f); static const float F[6]={1830,2470,3260,4180,5320,6480}; float x=0; for(int k=0;k<5;k++){ float u=t-k*.022f*(1+.3f*d.u()); if(u<=0) continue; float a=1-k*.17f; for(int i=0;i<6;i++) x+=sinf(TURN*F[i]*(1+.04f*k+.02f*v1)*u)*expf(-u/(.05f-.005f*i))*a*.16f; } return (x+tone(110,.04f)*.7f+n*expf(-t/.01f)*.4f)*h.power; }
        case CRASH: { over(2.2f); static const float F[9]={148,236,391,577,842,1290,1930,2870,4150}; float x=0; for(int k=0;k<4;k++){ float u=t-(k?.05f+.15f*k*(.6f+.8f*d.u()):0); if(u<=0) continue; float a=k?.55f/k:1; for(int i=0;i<9;i++) x+=sinf(TURN*F[i]*(1+.07f*k+.05f*(v1-1))*u)*expf(-u/(.26f-.022f*i))*a*.13f; x+=n*expf(-u/.025f)*a*.7f; } float gl=t>.03f?expf(-(t-.03f)/.35f):0; x+=(r.u()<.02f*gl+.002f?r.n()*1.6f:0)*gl+n*gl*.05f; return (x+tone(52*(1+.8f*expf(-t/.04f)),.14f)*1.3f)*(.35f+.75f*h.power); }
        case SWISH: over(.30f); { float e=t<.09f?t/.09f:expf(-(t-.09f)/.05f); float c=sinf(TURN*(320+1500*t)*t); return n*(.55f+.45f*c)*e*e*.20f*h.power; }
        case BEEP: case GO: { float f=h.what==GO?988:659, L=h.what==GO?.55f:.15f; over(L+.3f); float e=t<L?1:expf(-(t-L)/.04f); return (sinf(TURN*f*t)+.35f*sinf(TURN*2*f*t)+.2f*sinf(TURN*3*f*t))*e*.30f*h.power*std::min(1.f,t/.004f); }
        case PICK: { over(.7f); float x=0; static const float N[3]={72,79,84}; for(int i=0;i<3;i++){ const float u=t-i*.055f; if(u>0) x+=(sinf(TURN*hz(N[i])*u)+.4f*sinf(TURN*hz(N[i])*2*u))*expf(-u/.16f)*std::min(1.f,u/.002f); } return x*.20f*h.power; }          // something collected
        case BLAST: { // Pressurized nitrous injection rush + clean deep sub-bass thrust (zero robotic FM)
            over(2.2f);
            const float up=1.f-expf(-t/.045f), tail=expf(-std::max(0.f,t-1.35f)/.38f), e=up*tail;
            const float rush=(n*(.68f+.18f*sinf(TURN*14.f*t))+n*expf(-t/.035f)*.95f);
            const float sub=sinf(TURN*(52.f+24.f*up)*t)*.45f+sinf(TURN*(104.f+48.f*up)*t)*.14f;
            return tanhf((rush*.75f+sub)*1.15f)*e*.34f*h.power;
        }
        case CLICK: over(.09f); return (tone(1750,.010f)*.35f+tone(880,.018f)*.25f)*h.power;
        case CHIME: { over(2.4f); static const float N[4]={76,79,83,88}; float x=0; for(int i=0;i<4;i++){ float u=t-i*.085f; if(u>0) x+=sinf(TURN*hz(N[i])*u+1.6f*expf(-u/.2f)*sinf(TURN*hz(N[i])*3.5f*u))*expf(-u/.55f)*std::min(1.f,u/.002f); } return x*.16f*h.power; }
        case WHOOSH: over(.48f); { float e=t<.14f?(t/.14f):expf(-(t-.14f)/.075f); float dop=sinf(TURN*(260.f+1100.f*expf(-t*7.f))*t); return (n*(.62f+.25f*sinf(TURN*580*t))+dop*.14f)*e*e*.38f*h.power; }
        case HORN: over(.75f); { float e=std::min(1.f,t/.02f)*(t<.6f?1:expf(-(t-.6f)/.03f)); return tanhf(sinf(TURN*415*t)*.8f+sinf(TURN*523*t)*.8f+sinf(TURN*1246*t)*.3f)*e*.35f*h.power; }
        case SIREN: over(2.0f); { float f=620+420*(.5f-.5f*cosf(TURN*t*.9f)), ph=620*t+420*(.5f*t-.5f*sinf(TURN*t*.9f)/(TURN*.9f)); (void)f; float e=std::min(1.f,t/.08f)*std::min(1.f,(2-t)/.08f); return tanhf(1.6f*sinf(TURN*ph))*e*.22f*h.power; }
        case BACKFIRE: { // Authentic supersonic exhaust detonation: sharp broadband N-wave crack + deep muffler thump + organic random crackles (zero 430 Hz beep!)
            over(.34f);
            float x=0.f;
            const int bursts=2+(d.u()>.42f?1:0);
            float tOff=0.f;
            for(int k=0;k<bursts;k++){
                if(k>0) tOff+=.038f+.058f*d.u();
                const float u=t-tOff; if(u<=0.f) continue;
                const float a=(k==0?1.f:(k==1?(.48f+.26f*d.u()):(.25f+.20f*d.u())));
                const float f0=64.f+24.f*d.u();
                // Deep exhaust header pressure thump (pitch drops rapidly in first 6ms)
                const float thump=sinf(TURN*(f0*(1.f+2.1f*expf(-u/.0055f)))*u)*expf(-u/.024f)*.88f;
                // Sharp supersonic broadband crack (3ms hot shockwave + 11ms turbulent tailpipe burst)
                const float crack=n*(expf(-u/.0042f)*1.95f+expf(-u/.014f)*.62f);
                // Warm secondary pipe echo
                const float pipe=sinf(TURN*(f0*2.15f)*u)*expf(-u/.016f)*.22f;
                x+=(thump+crack+pipe)*a;
            }
            return tanhf(x*1.25f)*.48f*h.power;
        }
        case BOV: { // Authentic compressed-air Blow-Off Valve surge flutter (modulated broadband air rush, zero tonal sine whistle!)
            over(.34f);
            const float attack=std::min(1.f,t/.006f);
            const float env=attack*expf(-t/.095f);
            const float psssh=expf(-t/.026f)*1.15f;
            const float surge=powf(.5f+.5f*sinf(TURN*(17.5f*v1)*t),2.1f)*expf(-t/.11f);
            const float air=n*(psssh+surge*.85f);
            return tanhf(air*1.1f)*env*.36f*h.power;
        }
    }
    h.what=0; return 0; }

// ================================================================ 48,000 numbers a second
void Sound::render(float*L,float*Rr,float*fl,float*fr,int n){
    if(!ready){ ready=true; playing.reserve(64); for(int k=0;k<6;k++) have[k]=false; wind1.set(420,.45f); wind2.set(1500,.5f); gravel1.set(620,.8f); gravel2.set(2300,.9f); skid1.set(780,2.5f); skid2.set(1540,2.3f); pad1.set(1800,1.1f); pad2.set(360,1.3f); scrub1.set(440,1.05f); sea1.set(520,.45f); for(int k=0;k<3;k++){ tyre[k].set(780,.7f); hum_[k].set(150,1.2f); } scr1.set(1450,3); scr2.set(2900,5); scr3.set(640,1.5f); rain1.set(3400,.5f); rain2.set(1500,2.2f); turbo1.set(2800,2.8f); turbo2.set(4600,2.4f); radioF.set(1650,1.35f); }
    const Scene g=slot[newest.load(std::memory_order_acquire)]; while(got!=put.load(std::memory_order_acquire)){ if(playing.size()<60) playing.push_back(queue[got&31]); got++; }
    // Do not release the previous samples in the real-time callback. The
    // main thread collects them. A pending switch can wait one frame.
    if(!retiredList.load()){
        if(auto*p=comingList.exchange(nullptr)){
            if(tune&&tune->len()>0){
                prevTune=tune; prevAt=at; xfade=1.f; tuneStatic=1.f;
            }
            playlist.swap(*p);
            trackIdx=0; tune=playlist.empty()?nullptr:playlist[0];
            at=0; fade=prevTune?1.f:0.f;
            if(tune) songBpm=tune->bpm;
            retiredList.store(p);
        }
    }
    if(back.exchange(false)){ at=0; fade=.9f; }
    for(int i=0;i<n;i++){
        if((i&31)==0){ const float a=.045f; for(int k=0;k<6;k++){ auto&q=ear[k]; auto&w=g.bike[k]; if(w.gain>0&&(!have[k]||q.bike!=w.bike)){ if(!have[k]||q.gain<.004f){ eng[k].set(w.bike,k*7+3); q=w; q.gain=0; have[k]=true; } } bool same=q.bike==w.bike&&w.gain>0; q.revs+=((same?w.revs:q.revs)-q.revs)*a; q.gas+=(w.gas-q.gas)*a*2; q.gain+=((same?w.gain:0)-q.gain)*a; q.pan+=(w.pan-q.pan)*a; q.tune+=(w.tune-q.tune)*a; if(q.gain<1e-4f&&w.gain<=0) have[k]=false; farL[k].set(15000*expf(-w.far/110)+700); }
            auto go=[&](float&x,float y){ x+=(y-x)*.03f; }; go(s.wind,g.wind); go(s.gravel,g.gravel); go(s.skid,g.skid); go(s.roll,g.roll); go(s.sea,g.sea); go(s.hum,g.hum); go(s.rain,g.rain); go(s.insects,g.insects); go(s.muffle,g.muffle); go(s.scrape,g.scrape); go(s.siren,g.siren); go(s.sirenPan,g.sirenPan); go(s.sirenRate,g.sirenRate);
            go(s.brakePad,g.brakePad); go(s.brakeSpd,g.brakeSpd); go(s.frontLoad,g.frontLoad); go(s.wetRoad,g.wetRoad);
            go(s.turboSpool,g.turboSpool); go(s.tunnel,g.tunnel); go(s.nosBoost,g.nosBoost);
            for(int k=0;k<3;k++){ auto&c=carS[k]; auto&q=g.car[k]; if(c.gain<.003f&&q.gain>0){ c=q; c.gain=0; } go(c.gain,q.gain); if(q.gain>0){ go(c.pan,q.pan); go(c.rate,q.rate); c.size=q.size; } tyre[k].set(620*c.rate*c.rate,.6f); } go(worG,g.world*fxOn); go(musG,g.music*musicOn); wind1.set(200+430*s.wind,.5f); wind2.set(900+1500*s.wind,.55f); float c=17500*powf(.030f,s.muffle); mufL.set(c,.8f); mufR.set(c,.8f);
            // Dynamic pitch tracking for drilled stainless brake rotors, organic stick-slip tire rub & turbo turbine
            skidMod=std::clamp(skidLfo(r.n())*9.f,-1.f,1.f);
            const float spd=std::clamp(s.brakeSpd,0.f,1.2f);
            pad1.set(1250.f+1550.f*spd, 1.05f);                                // sintered pad / drilled rotor friction
            pad2.set(260.f+320.f*spd, 1.25f);                                  // hydraulic caliper / low-speed rotor bite
            scrub1.set(310.f+350.f*spd+65.f*skidMod, 1.05f);                   // grounded low-mid asphalt rubber shear
            const float fChirp=(610.f+360.f*spd)*(1.f+.14f*skidMod);
            skid1.set(fChirp, 2.35f);                                          // organic modulated tire chirp (zero flat whistle!)
            skid2.set(fChirp*1.84f, 2.05f);
            turbo1.set(2100.f+3800.f*s.turboSpool, 3.0f);
            turbo2.set(3600.f+4400.f*s.turboSpool, 2.4f);
        }
        float l=0,rr=0,wet=0; for(int k=0;k<6;k++) if(have[k]){ auto&q=ear[k]; float x=farL[k](eng[k].tick(q.revs,std::clamp(q.gas,0.f,1.f),q.tune))*q.gain*.42f, p=(q.pan+1)*TURN/8; l+=x*cosf(p)*1.414f; rr+=x*sinf(p)*1.414f; wet+=x; }
        const float a=r.n(), b=r.n(), gu=gusts(r.n())*60; gustV+=(gu-gustV)*.0002f; float bl=1+.35f*std::clamp(gustV,-1.f,1.f), w=s.wind*s.wind; wind1(a); wind2(b); float wx=wind1.bp*w*.36f*bl+wind2.bp*w*w*.035f; l+=wx+wind2.hp*w*w*.004f; rr+=wx*.9f+wind1.hp*w*w*.004f;
        l+=roll1(a)*s.roll*.75f; rr+=roll1.z*s.roll*.75f; if(s.gravel>.002f){ float gr=(r.u()<.05f?r.n()*4:0)+a*.35f; gravel1(gr); gravel2(gr); float x=(gravel1.bp+gravel2.bp*.6f)*s.gravel*.32f; l+=x; rr+=x*.85f; }
        // Realistic Turbocharger air-turbine spool rush (bandpassed compressor rush, zero harsh pure sine whistle)
        if(s.turboSpool>.04f){
            turbo1(a); turbo2(b);
            const float whine=(turbo1.bp*.58f+turbo2.bp*.32f)*s.turboSpool*s.turboSpool*.048f;
            l+=whine; rr+=whine*.95f; wet+=whine*1.2f;
        }
        // NOS sub-bass jet roar under active boost
        if(s.nosBoost>.02f){
            nosPh+=(54.f+24.f*s.nosBoost)/SR; if(nosPh>=1.f) nosPh-=1.f;
            const float sub=(sinf(TURN*nosPh)*.58f+sinf(TURN*nosPh*1.5f)*.22f+a*.12f)*s.nosBoost*.11f;
            l+=sub; rr+=sub; wet+=sub*.4f;
        }
        // 1. Realistic Drilled Disc-Brake Rotor & Sintered Pads (warm mechanical friction + caliper bite)
        if(s.brakePad>.003f){
            rotorPh+=(16.f+210.f*s.brakeSpd)/SR; if(rotorPh>=1.f) rotorPh-=1.f;
            const float holePulse=.76f+.24f*sinf(TURN*rotorPh)+.10f*sinf(TURN*rotorPh*2.f);
            const float slowBite=std::max(0.f,1.f-s.brakeSpd*5.5f)*s.brakePad;
            pad1(a*holePulse); pad2(b*(.75f+.25f*holePulse));
            float bx=(pad1.bp*.44f+pad1.hp*.08f+pad2.bp*(.56f+.60f*slowBite))*s.brakePad*.090f;
            l+=bx; rr+=bx*.96f; wet+=bx*.25f;
        }
        // 2. Heavy Front Braking Asphalt Rubber Load + Subtle ABS Pulse & 3. Organic Stick-Slip Rear Slide / Power-Drift
        if(s.frontLoad>.003f||s.skid>.003f){
            absPh+=14.5f/SR; if(absPh>=1.f) absPh-=1.f;
            slipPh+=(19.f+12.f*s.brakeSpd+4.f*skidMod)/SR; if(slipPh>=1.f) slipPh-=1.f;
            const float absMod=(s.frontLoad>.72f)?(.80f+.20f*sinf(TURN*absPh)):1.f;
            const float chatter=.64f+.36f*sinf(TURN*slipPh)*(0.75f+0.25f*skidMod);
            const float dry=1.f-.65f*s.wetRoad;
            scrub1(a*.85f+b*.35f);
            float sx=scrub1.bp*(s.frontLoad*.115f*absMod + s.skid*.125f);      // deep gritty rubber-on-tarmac shear
            if(s.skid>.004f){
                const float e=(a*.70f+b*.30f)*chatter;
                skid1(e); skid2(e);
                const float chirp=tanhf((skid1.bp*1.15f+skid2.bp*.45f)*1.35f)*s.skid*dry*.065f;
                const float wetHiss=(pad1.hp*.45f+scrub1.hp*.30f)*s.skid*s.wetRoad*.052f;
                sx+=chirp+wetHiss;
            }
            l+=sx; rr+=sx*.94f; wet+=sx*.35f;
        }
        if(s.sea>.01f){ waveV+=(waves(r.n())*220-waveV)*.00003f; sea1(b); float x=sea1.lp*(.55f+.45f*std::clamp(waveV,-1.f,1.f))*s.sea*.040f; l+=x; rr+=x*.7f; } if(s.insects>.01f){ phIns+=1/SR; if(phIns>10) phIns-=10; float z=sinf(TURN*4150*phIns)*std::max(0.f,sinf(TURN*31*phIns))*(sinf(TURN*.8f*phIns)>-.2f?1:0)*s.insects*.0030f; rr+=z; l+=z*.4f; } if(s.hum>.01f){ ins(a); l+=ins.lp*s.hum*.012f; rr+=ins.lp*s.hum*.012f; }
        if(s.rain>.01f){ if(r.u()<.0009f) dropE=.35f+.65f*r.u(); dropE*=.9958f; rain1(b); rain2(a*dropE); float x=(rain1.bp*.030f+rain1.hp*.010f)*s.rain, y=rain2.bp*.10f*s.rain; l+=x+y; rr+=x*.8f+rain1.lp*.010f*s.rain+y*.6f; }
        for(auto&h:playing) if(h.what){ float p=(h.pan+1)*TURN/8, x=oneShot(h)*.55f; bool menu=h.what==CLICK||h.what==CHIME||h.what==BEEP||h.what==GO||h.what==WHOOSH||h.what==PICK; float k=menu?1/std::max(.2f,worG):1; l+=x*cosf(p)*1.414f*k; rr+=x*sinf(p)*1.414f*k; wet+=x*(menu?.1f:(h.what==BACKFIRE?1.35f:.8f)); }
        for(int k=0;k<3;k++) if(carS[k].gain>.002f){ auto&c=carS[k]; float e=k==0?a:k==1?b:-a; tyre[k](e); carPh[k]+=(c.size>0?38.f:56.f)*c.rate/SR; carPh[k]-=floorf(carPh[k]); float p1=carPh[k]*TURN; hum_[k](sinf(p1)+.6f*sinf(p1*2+1)+.45f*sinf(p1*3+2)+.3f*sinf(p1*4.5f)); float x=(tyre[k].bp*.55f+tyre[k].lp*.25f+hum_[k].lp*(c.size>0?.34f:.20f))*c.gain*.34f, p=(c.pan+1)*TURN/8; l+=x*cosf(p)*1.414f; rr+=x*sinf(p)*1.414f; wet+=x*.4f; }
        if(s.siren>.004f){ sirLfo+=.52f/SR; sirLfo-=floorf(sirLfo); float up=.5f-.5f*cosf(TURN*sirLfo); sirPh+=(640+520*up)*s.sirenRate/SR; sirPh-=floorf(sirPh); float w0=sinf(TURN*sirPh), x=tanhf(2.2f*w0+.5f*sinf(TURN*2*sirPh))*s.siren*.074f, p=(s.sirenPan+1)*TURN/8; l+=x*cosf(p)*1.414f; rr+=x*sinf(p)*1.414f; wet+=x*1.2f; }
        if(s.scrape>.004f){ if(r.u()<.0016f) scrE=.5f+r.u(); scrE*=.9990f; float e=a*(.35f+scrE); scr1(e); scr2(e); scr3(b); float x=(scr1.bp*.8f+scr2.bp*.6f+scr3.bp*.5f)*std::min(1.2f,s.scrape)*.34f; l+=x; rr+=x*.92f; wet+=x*.3f; }
        // Room reverb + concrete Tunnel reverb when riding inside a tunnel/underpass
        float e1,e2,t1,t2; room(wet,e1,e2); tunHall(wet*s.tunnel,t1,t2);
        l=(l+e1*.13f+t1*.52f*s.tunnel)*worG; rr=(rr+e2*.13f+t2*.52f*s.tunnel)*worG;
        // Music playback with smooth station crossfade, subtle FM tuning static, multi-track progression, tunnel ducking (-32%) and NOS sub-bass punch
        float ml=0,mr=0;
        if(tune&&tune->len()){
            if(at>=tune->len()){ if(playlist.size()>1){ trackIdx=(trackIdx+1)%playlist.size(); tune=playlist[trackIdx]; songBpm=tune->bpm; fade=0; } at=0; }
            fade=std::min(1.f,fade+1/(SR*.65f));
            float rawL=tune->l[at], rawR=tune->r[at];
            if(xfade>0.f){
                xfade=std::max(0.f,xfade-1.f/(SR*.35f));
                const float newW=1.f-xfade;
                rawL*=newW; rawR*=newW;
                if(prevTune&&prevTune->len()>0){
                    if(prevAt>=prevTune->len()) prevAt=0;
                    rawL+=prevTune->l[prevAt]*xfade;
                    rawR+=prevTune->r[prevAt]*xfade;
                    prevAt++;
                }
                if(xfade<=0.f) prevTune.reset();
            }
            if(tuneStatic>0.f){
                tuneStatic=std::max(0.f,tuneStatic-1.f/(SR*.22f));
                radioF(a);
                const float env=sinf(tuneStatic*3.1415926f);
                const float hiss=radioF.bp*env*.045f;
                rawL+=hiss; rawR+=hiss*.92f;
            }
            const float tunDuck=1.f-.32f*s.tunnel;
            ml=mufL(rawL)*fade*musG*.42f*tunDuck; mr=mufR(rawR)*fade*musG*.42f*tunDuck;
            if(s.nosBoost>.02f){ ml+=subL(ml)*.55f*s.nosBoost; mr+=subR(mr)*.55f*s.nosBoost; }
            at++;
        } else if(xfade>0.f){
            xfade=std::max(0.f,xfade-1.f/(SR*.25f));
            if(prevTune&&prevTune->len()>0){
                if(prevAt>=prevTune->len()) prevAt=0;
                const float tunDuck=1.f-.32f*s.tunnel;
                ml=mufL(prevTune->l[prevAt])*xfade*musG*.42f*tunDuck;
                mr=mufR(prevTune->r[prevAt])*xfade*musG*.42f*tunDuck;
                prevAt++;
            }
            if(xfade<=0.f) prevTune.reset();
        }
        float pk=std::max(fabsf(l+ml),fabsf(rr+mr)); limit+=(std::min(1.f,.60f/std::max(pk,1e-5f))-limit)*(pk*limit>.60f?.08f:.00012f); auto soft=[](float x){ float a=fabsf(x); return a<.60f?x:copysignf(.60f+.11f*tanhf((a-.60f)/.11f),x);          /* never above .71: compressing the sound for a video adds a little on top */ }; L[i]=soft((l+ml)*limit); Rr[i]=soft((rr+mr)*limit); if(fl){ fl[i]=soft(l*limit); fr[i]=soft(rr*limit); } }
    playing.erase(std::remove_if(playing.begin(),playing.end(),[](const Shot&h){ return h.what==0; }),playing.end()); if(tune) beat=at/SR*tune->bpm/60; }

bool decodeAudioFile(const std::string&path,Tune&out){
    constexpr size_t MAX_FRAMES=48000u*600u; // cap at 10 min stereo to bound memory
#ifdef __APPLE__
    @autoreleasepool {
        NSString*nsPath=[NSString stringWithUTF8String:path.c_str()];
        if(!nsPath) return false;
        NSURL*url=[NSURL fileURLWithPath:nsPath];
        NSError*err=nil;
        AVAudioFile*file=[[AVAudioFile alloc]initForReading:url error:&err];
        if(!file||err) return false;
        AVAudioFormat*srcFmt=file.processingFormat;
        AVAudioFormat*dstFmt=[[AVAudioFormat alloc]initWithCommonFormat:AVAudioPCMFormatFloat32 sampleRate:48000.0 channels:2 interleaved:NO];
        if(!dstFmt) return false;
        AVAudioFrameCount totalFrames=(AVAudioFrameCount)file.length;
        if(totalFrames==0) return false;
        double ratio=48000.0/std::max(1.0,srcFmt.sampleRate);
        size_t estOut=std::min(MAX_FRAMES,size_t(totalFrames*ratio)+4096);
        out.l.clear(); out.r.clear(); out.l.reserve(estOut); out.r.reserve(estOut);
        AVAudioConverter*conv=[[AVAudioConverter alloc]initFromFormat:srcFmt toFormat:dstFmt];
        if(!conv) return false;
        const AVAudioFrameCount chunk=16384;
        AVAudioPCMBuffer*inBuf=[[AVAudioPCMBuffer alloc]initWithPCMFormat:srcFmt frameCapacity:chunk];
        AVAudioPCMBuffer*outBuf=[[AVAudioPCMBuffer alloc]initWithPCMFormat:dstFmt frameCapacity:(AVAudioFrameCount)(chunk*ratio+1024)];
        if(!inBuf||!outBuf) return false;
        __block bool eof=false;
        while(!eof&&out.l.size()<MAX_FRAMES){
            outBuf.frameLength=0; NSError*cErr=nil;
            AVAudioConverterOutputStatus st=[conv convertToBuffer:outBuf error:&cErr withInputFromBlock:^AVAudioBuffer*_Nullable(AVAudioPacketCount,AVAudioConverterInputStatus*outStatus){
                if(eof){ *outStatus=AVAudioConverterInputStatus_EndOfStream; return nil; }
                inBuf.frameLength=0; NSError*rErr=nil;
                if(![file readIntoBuffer:inBuf error:&rErr]||inBuf.frameLength==0){ eof=true; *outStatus=AVAudioConverterInputStatus_EndOfStream; return nil; }
                *outStatus=AVAudioConverterInputStatus_HaveData;
                return inBuf;
            }];
            if(cErr||st==AVAudioConverterOutputStatus_Error) break;
            size_t n=std::min(size_t(outBuf.frameLength),MAX_FRAMES-out.l.size());
            if(n>0){
                const float*ch0=outBuf.floatChannelData[0], *ch1=outBuf.floatChannelData[1];
                out.l.insert(out.l.end(),ch0,ch0+n);
                out.r.insert(out.r.end(),ch1,ch1+n);
            }
            if(st==AVAudioConverterOutputStatus_EndOfStream) break;
        }
        return !out.l.empty();
    }
#elif defined(__linux__)
    // Bounded external decode (mp3/m4a/wav) via ffmpeg without invoking a shell.
    // Falls back cleanly to loadWavFallback() if ffmpeg is absent.
    int pipefd[2];
    if(pipe(pipefd)!=0) return false;
    pid_t pid=fork();
    if(pid<0){ close(pipefd[0]); close(pipefd[1]); return false; }
    if(pid==0){
        close(pipefd[0]);
        dup2(pipefd[1],STDOUT_FILENO);
        close(pipefd[1]);
        int devnull=open("/dev/null",O_WRONLY);
        if(devnull>=0){ dup2(devnull,STDERR_FILENO); close(devnull); }
        const char*argv[]={"ffmpeg","-nostdin","-v","error","-i",path.c_str(),
                           "-t","600","-f","f32le","-ac","2","-ar","48000","-",nullptr};
        execvp("ffmpeg",const_cast<char*const*>(argv));
        _exit(127);
    }
    close(pipefd[1]);
    out.l.clear(); out.r.clear();
    float buf[4096]; // 2048 stereo frames per read
    size_t carry=0;
    uint8_t*raw=reinterpret_cast<uint8_t*>(buf);
    while(out.l.size()<MAX_FRAMES){
        ssize_t got=read(pipefd[0],raw+carry,sizeof(buf)-carry);
        if(got<=0) break;
        size_t bytes=carry+size_t(got);
        size_t frames=bytes/(2*sizeof(float));
        size_t take=std::min(frames,MAX_FRAMES-out.l.size());
        for(size_t i=0;i<take;++i){
            out.l.push_back(std::clamp(buf[i*2],-1.f,1.f));
            out.r.push_back(std::clamp(buf[i*2+1],-1.f,1.f));
        }
        size_t used=frames*2*sizeof(float);
        carry=bytes-used;
        if(carry>0) memmove(raw,raw+used,carry);
    }
    close(pipefd[0]);
    int status=0;
    waitpid(pid,&status,0);
    if(!WIFEXITED(status)||WEXITSTATUS(status)!=0||out.l.empty()){
        out.l.clear(); out.r.clear();
        return false;
    }
    return true;
#else
    (void)path; (void)out; return false;
#endif
}

#ifdef __APPLE__          // on Windows: win/sound.cpp
void Sound::start(){ if(getenv("MUTE")) return; AVAudioEngine*e=[AVAudioEngine new]; AVAudioFormat*f=[[AVAudioFormat alloc]initStandardFormatWithSampleRate:SR channels:2]; Sound*me=this; AVAudioSourceNode*n=[[AVAudioSourceNode alloc]initWithFormat:f renderBlock:^OSStatus(BOOL*silence,const AudioTimeStamp*t,AVAudioFrameCount c,AudioBufferList*o){ me->render((float*)o->mBuffers[0].mData,(float*)o->mBuffers[1].mData,nullptr,nullptr,int(c)); return noErr; }]; [e attachNode:n]; [e connect:n to:e.mainMixerNode format:f]; NSError*er=nil; if(![e startAndReturnError:&er]) fprintf(stderr,"no sound: %s\n",er.localizedDescription.UTF8String); live=(void*)CFBridgingRetain(@[e,n]); }
void Sound::stop(){ if(live){ NSArray*a=(NSArray*)CFBridgingRelease(live); [(AVAudioEngine*)a[0] stop]; live=nullptr; } }
#endif
