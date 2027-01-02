// Spray, dust, smoke, sparks, skidmarks: small clouds & tarmac rubber marks. Plain C++, a few hundred at a time.
#pragma once
#include "renderer.h"
#include "bike_pose.h"
#include "exhaust.h"
#include "pickups.h"
struct Puff { float3 p,v,col; float age,life,s0,s1,a,grav,drag,rot,spin,seed; int kind; };          // kind 0 = cloud, 1 = burning gas, 2 = spark
struct Skid { float3 p,n; float yaw,hw,hl,age,life,a; };                                              // persistent black rubber tarmac decal (kind 3)
struct Effects {
    std::vector<Puff> all; std::vector<Skid> skids; uint32_t n=1; std::vector<float> owed; float skidOwed=0; float R(){ n=n*1664525u+1013904223u; return (n>>8)/16777216.f; } float Q(){ return R()*2-1; }
    void add(const Puff&q){ if(all.size()<1500) all.push_back(q); }
    void addSkid(const Skid&s){ if(skids.size()>=320) skids.erase(skids.begin()); skids.push_back(s); }
    void step(float dt){
        size_t k=0; for(auto&q:all){ q.age+=dt; if(q.age>=q.life) continue; q.v.y-=q.grav*dt; q.v*=expf(-q.drag*dt); q.p+=q.v*dt; q.rot+=q.spin*dt; all[k++]=q; } all.resize(k);
        size_t m=0; for(auto&s:skids){ s.age+=dt; if(s.age>=s.life) continue; skids[m++]=s; } skids.resize(m);
    }
    void draw(std::vector<Sprite>&o,const Camera&c,float3 move,float open) const {
        const float3 eye=c.eye, fd=normalize(c.at-c.eye), rt=normalize(cross(v3(0,1,0),fd)), up=cross(fd,rt);
        // Persistent rubber skidmarks on tarmac (rendered first so smoke/flames layer cleanly on top)
        for(const auto&s:skids){
            if(length(s.p-eye)>140.f) continue;
            const float u=s.age/s.life, fade=s.a*(1.f-u*u);
            if(fade>.015f) o.push_back({make_float4(s.p,s.hw),make_float4(s.n,fade),simd_make_float4(s.yaw,3,s.hl/std::max(s.hw,.02f),0)});
        }
        for(auto&q:all){ float u=q.age/q.life;
            if(q.kind==1){ if(length(q.p-eye)>.6f) o.push_back(fire(q.p,q.s0+(q.s1-q.s0)*sqrtf(u),q.col*((1-u)*(1-u)),q.seed+q.age*9,q.rot,1.25f)); continue; }
            if(q.kind==2){ float3 v=q.v-move; float x=dot(v,rt), y=dot(v,up), d=length(q.p-eye), thick=std::max(q.s0*.42f,d*.0008f), half=std::max(thick,.5f*open*hypotf(x,y)); o.push_back({make_float4(q.p,thick),make_float4(q.col*((1-u*u)*1.5f),1),simd_make_float4(atan2f(y,x),2,std::min(half/thick,60.f),q.seed)}); continue; }          /* a spark is a line: as long as its way across the picture while the shutter is open */
            float in=std::min(1.f,u*7), a=q.a*in*(1-u)*(1-u), d=length(q.p-eye); a*=std::clamp((d-.5f)/1.6f,0.f,1.f); if(a>.004f) o.push_back({make_float4(q.p,q.s0+(q.s1-q.s0)*sqrtf(u)),make_float4(q.col,a),simd_make_float4(q.rot,0,1,q.seed)}); }
    }
    // light that reaches a cloud at this place: sky and sun by day, the street lamps by night
    float hour=-1.f;
    DayLight daylight{};
    float3 lightAt(const World&w,float3 p) const {
        const TrackDef&d=w.trk.def;
        const float night=hour<0?d.night:daylight.night;
        const float3 sky=(hour<0?d.sun:daylight.sunCol)*.055f+v3(.10f,.115f,.14f)*(d.biome==COAST?.9f:1.5f);
        if(night<.01f) return sky;
        float3 c=v3(.018f,.024f,.043f);
        if(const auto* local=w.lightsNear(p.x,p.z)){
            for(uint16_t index:local->ids){
                if(index==65535) break;
                const auto& l=w.props.lamps[index];
                const float3 q=l.posR.xyz-p;
                const float r2=dot(q,q),R2=l.posR.w*l.posR.w;
                if(r2>=R2) continue;
                float a=1-r2/R2;
                if(l.dir.w>-1.f&&r2>.001f)
                    a*=sstep(l.dir.w,1.f,dot(-q,l.dir.xyz)/sqrtf(r2));
                c+=l.col.xyz*(a*a/(r2+3)*.075f);
            }
        }
        return sky*(1-night)+c*night;
    }
    // a wheel at speed: light dust on dry ground, grains when it brakes or leaves the tarmac. hard = braking 0..1, off = beside the road 0..1, far = 1 near .. 0 far
    void tyre(float3 at,float3 f,float3 r,float v,float hard,float off,float far,float3 L,float dt){
        const float rush=sstep(7.f,42.f,v), loose=std::max(off,hard*.8f); const float3 dust=L*(off>.3f?v3(1.75f,1.45f,1.08f):v3(1.95f,1.80f,1.60f));
        for(int k=int((30.f*rush+34.f*loose*std::min(1.f,v/10))*far*dt+R());k>0;k--){ Puff q={}; q.p=at-f*(R()*v*dt)+r*(Q()*.07f)+v3(0,.07f,0); q.v=f*(v*(.42f+.38f*R()))+r*(Q()*(.35f+.9f*rush))+v3(0,.25f+.60f*R()+.5f*loose,0);
            q.rot=R()*6.3f; q.spin=Q()*1.3f; q.seed=R()*9; q.life=.50f+.60f*R(); q.age=.13f*q.life; q.s0=.15f; q.s1=.60f+.75f*rush+.5f*loose*R(); q.a=.15f+.20f*rush+.14f*loose; q.grav=-.05f; q.drag=2.3f; q.col=dust; add(q); }
        if(loose>.15f) for(int k=int(46.f*loose*far*std::min(1.f,v/9)*dt+R());k>0;k--){ Puff q={}; q.p=at+r*(Q()*.06f)+v3(0,.05f,0); q.v=f*(v*(.35f+.45f*R()))+r*(Q()*1.9f)+v3(0,.9f+2.3f*R(),0); q.life=.25f+.30f*R(); q.s0=.014f+.014f*R(); q.s1=q.s0; q.a=1.3f; q.grav=9.8f; q.drag=.7f; q.seed=R()*9; q.col=L*v3(.34f,.29f,.23f)*(.5f+R()); add(q); }
    }
    void water(float3 at,float3 f,float3 r,float v,float far,float3 L,float dt){          // the same wheel on a wet road: a low fan and fine mist
        const float rush=sstep(4.f,34.f,v); for(int k=int(30.f*rush*far*dt+R());k>0;k--){ Puff q={}; const bool fan=R()<.4f; q.p=at-f*(R()*v*dt)+v3(0,.10f,0); q.v=f*(v*(.30f+.25f*R()))+r*(Q()*(fan?2.6f:1.2f))+v3(0,fan?.8f+R():.7f+1.5f*rush*R(),0); q.rot=R()*6.3f; q.spin=Q(); q.seed=R()*9; q.life=fan?.26f:.55f+.35f*R(); q.s0=fan?.07f:.16f; q.s1=fan?.42f:1.1f+1.0f*rush; q.a=fan?.24f:.11f; q.grav=fan?7.f:1.2f; q.drag=fan?1.1f:2.2f; q.col=L*(fan?2.2f:1.5f); add(q); } }
    // the cars near the camera, two rear wheels each
    void traffic(const Race&g,const World&w,float dt,float3 eye,bool rainOn){
        if(dt<=0||w.trk.def.biome!=CITY) return; const bool wet=rainOn||w.trk.def.wet>.7f;
        for(const auto&k:g.car){ if(k.v<6.f||fabsf(k.x)>1e5f) continue; const float3 at=v3(k.x,k.y,k.z); const float d=length(at-eye); if(d>52.f) continue; const float far=1.f-.75f*sstep(14.f,52.f,d); const float3 f=v3(sinf(k.yaw),0,cosf(k.yaw)), r=v3(f.z,0,-f.x), L=lightAt(w,at+v3(0,.7f,0)); const bool dry=!wet||cityGrid().inTunnel(k.x,k.z);
            for(float s:{-.74f,.74f}){ const float3 p=at-f*1.35f+r*s; if(dry) tyre(p,f,r,k.v,std::clamp((k.brake-.4f)*1.6f,0.f,1.f),0,far*.7f,L,dt); else water(p,f,r,k.v,far,L,dt); } } }
    // what the wheels throw up, for every bike near the camera
    void ride(const Race&g,const World&w,float dt,float3 eye,bool rainOn=false){
        const Track&T=w.trk; owed.resize(g.b.size(),0); if(dt<=0) return;
        const float3 plNeon=(g.playerTune.neon>0&&g.playerTune.neon<int(neonList().size()))?neonList()[size_t(g.playerTune.neon)].col:v3(0,0,0);
        for(size_t i=0;i<g.b.size();i++){
            const Body&b=g.b[i]; float3 at=v3(b.x,b.y,b.z); if(b.state==AWAY||length(at-eye)>120) continue;
            if(b.state!=RIDING){ slide(g,w,int(i),dt); continue; }
            const float burnNow=(i==0)?std::max(g.burnout,.50f*sstep(.34f,.50f,fabsf(g.driftAngle))):0.f;          // a tyre spinning on the spot or sliding round in a circle
            if(b.speed<5&&burnNow<.04f) continue;
            float3 f=v3(sinf(b.yaw),0,cosf(b.yaw)), r=v3(f.z,0,-f.x);
            const float3 forward=f*cosf(b.grade)+v3(0,sinf(b.grade),0);
            const float3 normal=normalize(cross(forward,r));
            const float extension=i==0?.14f*std::clamp(g.playerTune.swingarm,0,2):0.f;
            const float3 back=at-forward*(.78f+extension);
            const bool covered=T.def.biome==CITY?cityGrid().inTunnel(b.x,b.z):T.roofed(b.s);
            float v=b.speed, wet=((rainOn||T.def.wet>.7f)&&!covered&&!b.air)?1.f:0.f, dirt=b.off;
            // Knee-down / footpeg & controlled-drift sparks on deep lean or aggressive slide!
            const float slideNow=(i==0)?std::max(g.rearSlide,g.powerSlide):0.f;
            if((fabsf(b.lean)>.44f||slideNow>.38f)&&v>15.f&&dirt<.25f&&!b.air){
                const float pegAmt=std::max(std::clamp((fabsf(b.lean)-.44f)/.30f,0.f,1.f), slideNow*.85f);
                if(R()<dt*(28.f+64.f*pegAmt)){
                    const float sg=(fabsf(b.lean)>.08f)?(b.lean>0?1.f:-1.f):(Q()<0?-1.f:1.f);
                    Puff sp={}; sp.kind=2; sp.p=at+r*(sg*.38f)-f*.24f+v3(0,.07f,0);
                    sp.v=f*(v*.34f)+r*(sg*(.7f+2.1f*R()))+v3(0,.55f+1.9f*R(),0);
                    sp.life=.14f+.26f*R(); sp.s0=.011f+.009f*R(); sp.grav=9.8f; sp.drag=.85f;
                    sp.col=v3(1.f,.58f+.28f*R(),.14f)*(24+22*R()); sp.seed=R(); add(sp);
                }
            }
            // Trailing incandescent embers during Nitro boost!
            if(b.nitro>.05f&&v>14.f&&burns(g,i)&&R()<dt*32.f){
                float3 exP, exD; exhaustNozzle(g,b,int(i),(i==0)?-0.14f*float(std::clamp(g.playerTune.swingarm,0,2)):0.f,exP,exD);
                Puff sp={}; sp.kind=2; sp.p=exP+exD*(.08f+.12f*R());
                sp.v=f*(v*.45f)+exD*(4.5f+5.5f*R())+v3(Q()*.9f,.10f+.65f*R(),Q()*.9f);
                sp.life=.12f+.18f*R(); sp.s0=.008f+.006f*R(); sp.grav=5.5f; sp.drag=1.6f;
                sp.col=v3(1.f,.64f,.18f)*(22+18*R()); sp.seed=R(); add(sp);
            }
            float slideSmoke=slideNow;
            // Persistent black rubber skidmarks on tarmac (drifts, burnouts & hard braking!)
            if(i==0&&!b.air&&dirt<.20f){
                const float behind=i==0&&g.stoppie>.05f?0.f:1.f;          // a wheel in the air leaves no mark and no smoke
                const float markAmt=behind*std::max(burnNow*1.15f, std::max(slideSmoke, std::clamp((b.brake-.76f)*4.2f,0.f,1.f)*sstep(6.f,14.f,v)));
                if(markAmt>.14f){
                    skidOwed+=dt*(burnNow>.05f?16.f:std::clamp(v*2.2f,12.f,44.f));
                    if(skidOwed>=1.f){
                        skidOwed-=floorf(skidOwed);
                        const float3 patchP=back+r*(sinf(b.lean)*.06f)+v3(0,.012f,0);
                        const float segLen=burnNow>.05f?.34f:std::clamp(v*.045f,.32f,.92f);
                        addSkid({patchP,normal,b.yaw,.125f+.035f*burnNow,segLen,0.f,18.f+6.f*burnNow,std::clamp(markAmt*(1.f-.35f*wet)*.78f,.12f,.82f)});
                    }
                }
            }
            // Thick neon-lit burnout tire smoke rising around rear wheel!
            if(burnNow>.04f&&dirt<.30f){
                const float3 L=lightAt(w,back+v3(0,.6f,0));
                const float3 smokeCol=L*.95f+v3(.14f,.145f,.155f)+plNeon*(.42f*burnNow);
                owed[i]+=dt*(16.f+60.f*burnNow); int k=int(owed[i]); owed[i]-=k;
                for(int j=0;j<k;j++){
                    Puff q={}; q.p=back+r*(Q()*.16f)+v3(0,.12f+.08f*R(),0);
                    q.v=-f*(.9f+2.6f*burnNow*R())+r*(Q()*(.8f+1.4f*burnNow))+v3(0,.55f+1.25f*burnNow*R(),0);
                    q.rot=R()*6.3f; q.spin=Q()*2.1f; q.seed=R()*9;
                    q.life=1.15f+1.05f*R(); q.s0=.16f+.08f*burnNow; q.s1=1.45f+1.4f*burnNow*R();
                    q.a=std::clamp(.17f+.25f*burnNow,.10f,.40f); q.grav=-.38f; q.drag=1.75f; q.col=smokeCol;
                    add(q);
                }
                continue;
            }
            if(wet<.5f&&!b.air&&!covered){ const float near_=1.f-.75f*sstep(18.f,80.f,length(at-eye)), hard=std::clamp((b.brake-.35f)*1.5f,0.f,1.f); const float3 L0=lightAt(w,back+v3(0,.7f,0)); if(i||g.stoppie<.05f) tyre(back,f,r,v,hard*.7f,dirt,near_,L0,dt); if(i||g.wheelie<.05f) tyre(at+forward*.72f,f,r,v,hard,dirt,near_*.5f,L0,dt); }
            float burn=(i==0&&g.stoppie>.05f?0.f:1.f)*std::max(std::clamp((b.brake-.75f)*4,0.f,1.f)*(1-wet), slideSmoke*(1-.50f*wet))*(1-dirt)*std::clamp((v-6)/12,0.f,1.f);
            const float sprayLod=1.f-.80f*sstep(24.f,88.f,length(at-eye));
            const float3 bikeNeon=(i==0)?plNeon:(b.who>=0&&b.who<int(riderList().size())&&b.who!=COP()&&riderList()[size_t(b.who)].crew>=0?crewList()[size_t(riderList()[size_t(b.who)].crew)].colour*.85f:v3(0,0,0));
            float rate=wet*sprayLod*std::min(1.f,v/16)*(rainOn?82.f:56.f)+dirt*std::min(1.f,v/12)*42+burn*42; owed[i]+=rate*dt; int k=int(owed[i]); owed[i]-=k; if(!k) continue; float3 L=lightAt(w,back+v3(0,.7f,0)); float3 soil=T.def.biome==DESERT?v3(.62f,.36f,.18f):T.def.biome==ALPINE?v3(.40f,.38f,.34f):T.def.biome==CITY?v3(.4f,.4f,.4f):v3(.46f,.36f,.24f); for(int j=0;j<k;j++){ float u=R(); Puff q={}; q.p=back+r*(Q()*.09f)+f*(u*v*dt)+v3(0,.10f,0); q.rot=R()*6.3f; q.spin=Q()*1.5f; q.seed=R()*9;
                if(wet>0&&burn<.35f){
                    // Two low fans of water and finer, slower mist illuminated by bike underglow & street lamps.
                    const float rush=sstep(5.f,48.f,v), side=Q()<0?-1.f:1.f;
                    const bool fan=R()<.56f;
                    q.p=back-forward*(v*dt*u)+r*(side*.065f)+normal*.075f;
                    q.v=forward*(v*(.32f+.28f*R()))+r*(side*(fan?1.45f+3.2f*rush:.55f+1.7f*rush))
                        +normal*(fan?.65f+1.3f*R():1.4f+2.2f*rush*R());
                    q.life=fan?.21f+.12f*R():.44f+.26f*R();
                    q.s0=fan?.050f:.105f;
                    q.s1=fan?.24f+.30f*rush:.62f+1.12f*rush;
                    q.a=(fan?.31f:.125f)*(.58f+.68f*rush);
                    q.grav=fan?8.4f:3.2f; q.drag=fan?1.12f:2.25f;
                    q.col=L*(fan?2.65f:1.70f)+bikeNeon*(fan?.28f:.18f);
                    q.col+=v3(.22f,.010f,.003f)*b.brake;
                }
                else if(dirt>0){ q.v=f*(v*(.35f+.25f*R()))+r*(Q()*1.6f)+v3(0,.7f+1.2f*R(),0); q.life=.9f+.9f*R(); q.s0=.18f; q.s1=1.5f+1.4f*R(); q.a=.20f*dirt; q.grav=.2f; q.drag=1.9f; q.col=L*soil*2.0f; }
                else if(burn>0){ q.v=f*(v*(.28f+.20f*R()))+r*(Q()*.9f)+v3(0,.65f+.65f*R(),0); q.life=.90f+.70f*R(); q.s0=.16f; q.s1=1.45f+R(); q.a=.22f*burn; q.grav=-.34f; q.drag=2.0f; q.col=L*.95f+v3(.07f,.07f,.07f)+bikeNeon*.32f; } else continue; add(q); } } }
    // a bike sliding on its side: sparks from the metal, dust or spray; the rider rolling beside it
    void slide(const Race&g,const World&w,int i,float dt){ const Body&b=g.b[i]; const Track&T=w.trk; if(b.state>LIE) return; float3 at=v3(b.x,b.y,b.z), v=v3(b.bvx,0,b.bvz), f=v3(sinf(b.yaw),0,cosf(b.yaw)), L=lightAt(w,at+v3(0,.7f,0)); float sp=b.speed; bool soft=b.off>.4f, wet=T.def.wet>.7f&&!T.roofed(b.s); float3 soil=T.def.biome==DESERT?v3(.62f,.36f,.18f):v3(.44f,.38f,.30f);
        owed[i]+=(sp>3?(soft?0:sp*9)+30:0)*dt; int k=int(owed[i]); owed[i]-=k; for(int j=0;j<k;j++){ float3 p=at+f*(Q()*.75f)+v3(Q()*.12f,.05f,Q()*.12f); if(!soft&&R()<sp*9/(sp*9+30)){ Puff q={}; q.kind=2; q.p=p; q.v=v*(.45f+.5f*R())+v3(Q()*2.4f,.6f+2.6f*R(),Q()*2.4f); q.life=.16f+.42f*R(); q.s0=.009f+.010f*R(); q.grav=9.8f; q.drag=.9f; q.col=v3(1,.50f+.25f*R(),.14f)*(16+22*R()); q.seed=R(); add(q); } else puff(p,v*.4f+v3(Q(),.7f+R(),Q()),wet?L*1.1f:soft?L*soil*2.f:L*.85f,wet?.10f:soft?.26f:.13f,1.3f+R()); }
        const float3 h=g.doll[i].p[0], hv=(h-g.doll[i].q[0])/DT; if(b.state==FALL&&length(hv)>3&&h.y<at.y+.9f&&R()<22*dt) puff(h-v3(0,.2f,0),hv*.35f+v3(Q()*.7f,.5f,Q()*.7f),soft?L*soil*2.f:L*.85f,soft?.28f:.12f,1.0f+R()*.8f); }
    void puff(float3 p,float3 v,float3 col,float a,float size){ Puff q={}; q.p=p; q.v=v; q.rot=R()*6.3f; q.spin=Q()*1.5f; q.seed=R()*9; q.life=.7f+.8f*R(); q.s0=.16f; q.s1=size; q.a=a; q.grav=.1f; q.drag=2.0f; q.col=col; add(q); }
    // bangs: metal on metal, glass, plastic
    void bangs(const Race&g,const World&w,float3 eye){ for(auto&e:g.events) if(e.rider>=0&&e.rider<int(g.b.size())){ const Body&b=g.b[e.rider]; float3 at=v3(b.x,b.y+.55f,b.z); if(length(at-eye)>150) continue; float3 r=v3(cosf(b.yaw),0,-sinf(b.yaw)), f=v3(sinf(b.yaw),0,cosf(b.yaw)); if(e.kind==HIT_RAIL) sparks(at+r*((b.d>0?1:-1)*.42f),f*b.speed*.8f,int(14+56*e.power)); if(e.kind==CLIP) sparks(at,f*b.speed*.7f,int(8+20*e.power));
        if(e.kind==HIT_CAR){ sparks(at,f*6.f,40); float3 L=lightAt(w,at); for(int i=0;i<70;i++){ Puff q={}; q.kind=2; q.p=at+v3(Q()*.5f,R()*.7f,Q()*.5f); q.v=f*(R()*9)+v3(Q()*4.5f,1.5f+4*R(),Q()*4.5f); q.life=.5f+.7f*R(); q.s0=.010f+.012f*R(); q.grav=9.8f; q.drag=.5f; q.col=L*(4+10*R()); q.seed=R(); add(q); } for(int i=0;i<10;i++) puff(at+v3(Q()*.6f,Q()*.4f,Q()*.6f),f*(R()*5)+v3(Q()*1.5f,1+R(),Q()*1.5f),L*.9f,.22f,1.6f+R()); } } }
    // Nitro, Perfect Shift & Pops-and-Bangs / Anti-Lag exhaust bursts (pitch & lean tracked to exact muffler exit!)
    static bool burns(const Race&g,size_t i){ return i>0||g.playerTune.level[UP_EXHAUST]>0; }          // no fire out of the exhaust a bike came with
    float popFlash=0;
    const Models* models=nullptr;
    float renderTime=0;
    void exhaustNozzle(const Race& g,const Body& b,int index,float extension,float3& outPos,float3& outDir) const {
        const int model=bikeList()[b.bike].model;
        const auto socket=exhaustSocket(model);
        const auto* m=models&&model<int(models->bike.size())?&models->bike[model]:nullptr;
        const auto pose=bikePose(b,true,false,(m?m->rw.z:-.72f)+extension,m?m->rr:.31f,
                                 m?m->fw.z:.72f,m?m->fr:.31f,renderTime,index,stanceOf(g,index));
        outPos=matrix_multiply(pose.body,make_float4(socket.tip,1)).xyz;
        outDir=normalize(matrix_multiply(pose.body,make_float4(socket.axis,0)).xyz);
    }
    // one ball of burning gas: many of them in a row are a flame, seen from any side
    static Sprite fire(float3 at,float size,float3 col,float seed,float rot=0,float stretch=1){ return {make_float4(at,size),make_float4(col,1),simd_make_float4(rot,2,stretch,20+fmodf(fabsf(seed),9.f))}; }
    void collected(const Race&g,float3 eye){
        for(auto&e:g.events){
            if(e.rider<0||e.rider>=int(g.b.size())||(e.kind!=BOOST&&e.kind!=PERFECT_SHIFT&&e.kind!=BACKFIRE)) continue;
            if(!burns(g,size_t(e.rider))) continue;
            const Body&b=g.b[e.rider]; const int model=bikeList()[b.bike].model; const ExhaustKit&kit=exhaustKit(model); const bool mine=e.rider==0;
            float3 exP,exD; exhaustNozzle(g,b,e.rider,mine?-0.14f*float(std::clamp(g.playerTune.swingarm,0,2)):0.f,exP,exD); if(length(exP-eye)>120) continue;
            const int stage=mine?g.playerTune.level[UP_EXHAUST]:1; const bool bang=e.kind==BACKFIRE; const FlameSpec pf=flameOf(mine?g.playerTune.flame:0,model);
            const float3 bf=v3(sinf(b.yaw),0,cosf(b.yaw)), c=pf.core*.45f+pf.outer*.55f;
            if(bang&&mine) popFlash=std::max(popFlash,.14f);
            // tongues of fire that tear off and stay behind, and a wisp of smoke after them
            if(bang) for(int i=0;i<1+stage;i++){ Puff q={}; q.kind=1; q.p=exP+exD*(kit.length*(.25f+.35f*R())); q.v=bf*(b.speed*(.90f-.05f*i))+exD*(2.2f+3.f*R())+v3(Q()*.5f,.35f+.6f*R(),Q()*.5f); q.life=(.10f+.09f*R())*(.8f+.25f*stage); q.s0=kit.width*(.9f+.5f*R())*e.power; q.s1=q.s0*(1.8f+.7f*R()); q.grav=-1.2f; q.drag=.8f; q.rot=R()*6.3f; q.seed=R()*9; q.a=1; q.col=(pf.core*.15f+pf.outer*.9f)*(1.3f*e.power); add(q); }
            if(bang&&stage>1){ Puff q={}; q.p=exP+exD*(.35f+.3f*R()); q.v=bf*(b.speed*.72f)+exD*1.5f+v3(Q()*.4f,.5f+.4f*R(),Q()*.4f); q.rot=R()*6.3f; q.spin=Q()*2; q.seed=R()*9; q.life=.45f+.35f*R(); q.s0=.08f; q.s1=.55f+.4f*R(); q.a=.10f*e.power; q.grav=-.3f; q.drag=1.8f; q.col=v3(.10f,.10f,.11f); add(q); }
            for(int i=0,n=bang?5+5*stage:16;i<n;i++){ Puff q={}; q.kind=2; q.p=exP+exD*(.04f+.08f*R()); q.v=bf*(b.speed*.55f)+exD*(5.5f+7.5f*R())+v3(Q()*1.3f,.15f+1.1f*R(),Q()*1.3f); q.life=(bang?.10f:.16f)+.05f*stage*R()+.12f*R(); q.s0=.006f+.006f*R(); q.grav=4.2f; q.drag=2.2f; q.col=(c+v3(.14f,.08f,.04f))*(18+18*R()); q.seed=R(); add(q); }
        } }
    // the flame that stands at the pipe: a steady jet with nitro, a ball of fire with every bang. Each bike has its own (exhaust.h)
    void glowing(const Race&g,std::vector<Sprite>&o,const Camera&cam,float t){
        const float3 eye=cam.eye, cfd=normalize(cam.at-cam.eye), crt=normalize(cross(v3(0,1,0),cfd)), cup=cross(cfd,crt);
        for(size_t idx=0;idx<g.b.size();idx++){ const auto&b=g.b[idx]; if(b.state!=RIDING||!burns(g,idx)) continue;
            const float bang=(idx==0)?std::max(std::min(1.3f,g.popFlash),std::min(1.f,popFlash*7.f)):0.f, jet=std::min(1.f,b.nitro*2.6f), burn=std::max(jet,bang);
            if(burn<=.03f) continue;
            const float swExt=(idx==0)?-0.14f*float(std::clamp(g.playerTune.swingarm,0,2)):0.f;
            float3 noz, exD; exhaustNozzle(g,b,int(idx),swExt,noz,exD);
            if(length(noz-eye)>140.f) continue;
            const int model=bikeList()[b.bike].model; const ExhaustKit&kit=exhaustKit(model); const FlameSpec pf=flameOf(idx==0?g.playerTune.flame:0,model); const int stage=idx==0?g.playerTune.level[UP_EXHAUST]:2;
            const float3 c0=pf.core, c1=pf.outer;
            const float sx=dot(exD,crt), sy=dot(exD,cup), sLen=hypotf(sx,sy), rot=(sLen>1e-3f)?atan2f(sy,sx):0.f;          // the way it points in the picture
            const float flick=.86f+.28f*R(), len=flameReach(kit,stage,burn)*flick, wide=kit.width*(.66f+.20f*stage)*(.55f+.45f*std::min(1.f,burn));
            // balls of gas one behind the other: white hot at the pipe, then the colour of this bike, torn at the end
            const int K=8; const float shake=fmodf(t*13.f,9.f);
            for(int k=0;k<K;k++){ const float u=(k+.35f)/K, belly=.42f+1.05f*sinf(3.14159f*std::min(1.f,.10f+u*.95f)), fade=(1-u)*(1-u*.4f);
                const float3 p=noz+exD*(len*u)+v3(0,.16f*len*u*u,0)+(crt*Q()+cup*Q())*(wide*.22f*u);
                const float3 col=(c0*std::max(0.f,1-u*2.4f)*2.6f+c1*((bang>jet?.9f:1.5f)*std::min(1.f,.25f+u*2.2f)))*(fade*burn*(.85f+.3f*R()));
                o.push_back(fire(p,wide*belly*(bang>jet?1.f:.84f),col,shake+k*1.7f,rot,1+1.5f*sLen)); }
            if(jet>.05f){          // nitro: the shock diamonds of a jet stand in the middle of it
                const float jl=.62f*len, r=.036f*flick, st=std::clamp(jl*.52f*std::max(.32f,sLen)/r,1.15f,8.2f);
                o.push_back({make_float4(noz+exD*(jl*.44f),r),make_float4((c0*.7f+v3(.3f,.3f,.3f))*(5.0f*jet),1.f),simd_make_float4(rot,2,st,3.3f+fmodf(t*5.1f,4.f))}); }
            // the light in the mouth of the pipe, and the haze it lights up around it
            o.push_back({make_float4(noz+exD*.03f,.085f*flick),make_float4((c0*.8f+c1*.3f)*(2.6f*burn),.95f),simd_make_float4(0,1,1,0)});
            o.push_back({make_float4(noz+exD*(len*.45f),len*.75f+.15f),make_float4(c1*(.12f*burn),1.f),simd_make_float4(0,1,1,0)});
        } }
    void sparks(float3 p,float3 v,int n){ for(int i=0;i<n;i++){ Puff q={}; q.kind=2; q.p=p+v3(Q()*.15f,R()*.2f,Q()*.15f); q.v=v*(.4f+.5f*R())+v3(Q()*3.2f,1.0f+3.5f*R(),Q()*3.2f); q.life=.25f+.55f*R(); q.s0=.014f+.012f*R(); q.grav=9.8f; q.drag=.6f; q.col=v3(1,.52f+.2f*R(),.16f)*(22+20*R()); q.seed=R(); add(q); } }
};
// everything loose in the air for one camera: clouds, sparks, skidmarks, rain. Used by the game and by the recorder
struct Show { Effects fx; std::vector<Sprite> spr; float rain=0; float3 last=v3(0,0,0);
    void step(const Race&g,const World&w,float dt,const Camera&c,bool cut,bool rainOn=false){ const float3 eye=c.eye, prev=last, move=cut||dt<1e-5f||length(eye-last)>6?v3(0,0,0):(eye-last)/dt; last=eye; if(cut){ fx.all.clear(); if(length(eye-prev)>120.f) fx.skids.clear(); } if(fx.hour>=0) fx.daylight=evalDayCycle(fx.hour,w.trk.def.biome); fx.popFlash=std::max(0.f,fx.popFlash-dt); fx.ride(g,w,dt,eye,rainOn); fx.traffic(g,w,dt,eye,rainOn); if(dt>0){ fx.bangs(g,w,eye); fx.collected(g,eye); } fx.step(dt); spr.clear(); fx.draw(spr,c,move,std::min(dt,.02f)*.7f); fx.glowing(g,spr,c,g.t); float in=((rainOn||(w.trk.def.biome==CITY&&w.trk.def.wet>.7f))&&!w.trk.roofed(g.b[0].s))?1.f:0.f; rain=cut?in:rain+(in-rain)*(1-expf(-dt*5)); } };
