// Spray, dust, smoke, sparks: small clouds that are born, drift, grow and fade. Plain C++, a few hundred at a time.
#pragma once
#include "renderer.h"
#include "pickups.h"
struct Puff { float3 p,v,col; float age,life,s0,s1,a,grav,drag,rot,spin,seed; int kind; };          // kind 0 = cloud, 2 = spark
struct Effects {
    std::vector<Puff> all; uint32_t n=1; std::vector<float> owed; float R(){ n=n*1664525u+1013904223u; return (n>>8)/16777216.f; } float Q(){ return R()*2-1; }
    void add(const Puff&q){ if(all.size()<1500) all.push_back(q); }
    void step(float dt){ size_t k=0; for(auto&q:all){ q.age+=dt; if(q.age>=q.life) continue; q.v.y-=q.grav*dt; q.v*=expf(-q.drag*dt); q.p+=q.v*dt; q.rot+=q.spin*dt; all[k++]=q; } all.resize(k); }
    void draw(std::vector<Sprite>&o,const Camera&c,float3 move,float open) const { const float3 eye=c.eye, fd=normalize(c.at-c.eye), rt=normalize(cross(v3(0,1,0),fd)), up=cross(fd,rt); for(auto&q:all){ float u=q.age/q.life;
        if(q.kind==2){ float3 v=q.v-move; float x=dot(v,rt), y=dot(v,up), d=length(q.p-eye), thick=std::max(q.s0*.42f,d*.0008f), half=std::max(thick,.5f*open*hypotf(x,y)); o.push_back({make_float4(q.p,thick),make_float4(q.col*((1-u*u)*1.5f),1),simd_make_float4(atan2f(y,x),2,std::min(half/thick,60.f),q.seed)}); continue; }          /* a spark is a line: as long as its way across the picture while the shutter is open */
        float in=std::min(1.f,u*7), a=q.a*in*(1-u)*(1-u), d=length(q.p-eye); a*=std::clamp((d-.5f)/1.6f,0.f,1.f); if(a>.004f) o.push_back({make_float4(q.p,q.s0+(q.s1-q.s0)*sqrtf(u)),make_float4(q.col,a),simd_make_float4(q.rot,0,1,q.seed)}); } }
    // light that reaches a cloud at this place: sky and sun by day, the street lamps by night
    static float3 lightAt(const World&w,float3 p){ const TrackDef&d=w.trk.def; if(d.night<.5f){ float3 s=d.sun; return s*.055f+v3(.10f,.115f,.14f)*(d.biome==COAST?.9f:1.5f); } float3 c=v3(.012f,.013f,.017f); for(auto&l:w.props.lamps){ float3 q=l.posR.xyz-p; float r2=dot(q,q),R2=l.posR.w*l.posR.w; if(r2<R2){ float a=1-r2/R2; c+=l.col.xyz*(a*a/(r2+3)*.055f); } } return c; }
    // what the wheels throw up, for every bike near the camera
    void ride(const Race&g,const World&w,float dt,float3 eye){ const Track&T=w.trk; owed.resize(g.b.size(),0); if(dt<=0) return; for(size_t i=0;i<g.b.size();i++){ const Body&b=g.b[i]; float3 at=v3(b.x,b.y,b.z); if(b.state==AWAY||length(at-eye)>120) continue; if(b.state!=RIDING){ slide(g,w,int(i),dt); continue; } if(b.speed<5) continue; float3 f=v3(sinf(b.yaw),0,cosf(b.yaw)), r=v3(f.z,0,-f.x), back=at-f*.80f; float v=b.speed, wet=T.def.wet>.7f&&!T.roofed(b.s)?1.f:0.f, dirt=b.off;
            // Knee-down / footpeg sparks on extreme cornering lean!
            if(fabsf(b.lean)>.56f&&v>18.f&&dirt<.25f&&!b.air){
                const float pegAmt=std::clamp((fabsf(b.lean)-.56f)/.28f,0.f,1.f);
                if(R()<dt*(24.f+48.f*pegAmt)){
                    const float sg=b.lean>0?1.f:-1.f;
                    Puff sp={}; sp.kind=2; sp.p=at+r*(sg*.42f)-f*.18f+v3(0,.06f,0);
                    sp.v=f*(v*.38f)+r*(sg*(.6f+1.8f*R()))+v3(0,.55f+1.8f*R(),0);
                    sp.life=.12f+.22f*R(); sp.s0=.010f+.008f*R(); sp.grav=9.8f; sp.drag=.9f;
                    sp.col=v3(1.f,.56f+.28f*R(),.14f)*(20+18*R()); sp.seed=R(); add(sp);
                }
            }
            float slideSmoke=(i==0)?std::max(g.rearSlide,g.powerSlide):0.f;
            float burn=std::max(std::clamp((b.brake-.75f)*4,0.f,1.f)*(1-wet), slideSmoke*(1-.55f*wet))*(1-dirt)*std::clamp((v-6)/12,0.f,1.f);
            float rate=wet*std::min(1.f,v/22)*46+dirt*std::min(1.f,v/12)*42+burn*34; owed[i]+=rate*dt; int k=int(owed[i]); owed[i]-=k; if(!k) continue; float3 L=lightAt(w,back+v3(0,.7f,0)); float3 soil=T.def.biome==DESERT?v3(.62f,.36f,.18f):T.def.biome==ALPINE?v3(.40f,.38f,.34f):T.def.biome==CITY?v3(.4f,.4f,.4f):v3(.46f,.36f,.24f); for(int j=0;j<k;j++){ float u=R(); Puff q={}; q.p=back+r*(Q()*.09f)+f*(u*v*dt)+v3(0,.10f,0); q.rot=R()*6.3f; q.spin=Q()*1.5f; q.seed=R()*9;
                if(wet>0&&burn<.35f&&R()<.8f){ q.v=f*(v*(.50f+.25f*R()))+r*(Q()*(.6f+v*.030f))+v3(0,1.0f+v*.045f*R(),0); q.life=.38f+.30f*R(); q.s0=.10f; q.s1=.55f+v*.020f; q.a=.085f+.07f*std::min(1.f,v/45); q.grav=3.5f; q.drag=2.6f; q.col=L*1.25f; }
                else if(dirt>0){ q.v=f*(v*(.35f+.25f*R()))+r*(Q()*1.6f)+v3(0,.7f+1.2f*R(),0); q.life=.9f+.9f*R(); q.s0=.18f; q.s1=1.5f+1.4f*R(); q.a=.20f*dirt; q.grav=.2f; q.drag=1.9f; q.col=L*soil*2.0f; }
                else if(burn>0){ q.v=f*(v*(.28f+.20f*R()))+r*(Q()*.9f)+v3(0,.65f+.65f*R(),0); q.life=.85f+.65f*R(); q.s0=.15f; q.s1=1.35f+R(); q.a=.19f*burn; q.grav=-.32f; q.drag=2.1f; q.col=L*.95f+v3(.06f,.06f,.06f); } else continue; add(q); } } }
    // a bike sliding on its side: sparks from the metal, dust or spray; the rider rolling beside it
    void slide(const Race&g,const World&w,int i,float dt){ const Body&b=g.b[i]; const Track&T=w.trk; if(b.state>LIE) return; float3 at=v3(b.x,b.y,b.z), v=v3(b.bvx,0,b.bvz), f=v3(sinf(b.yaw),0,cosf(b.yaw)), L=lightAt(w,at+v3(0,.7f,0)); float sp=b.speed; bool soft=b.off>.4f, wet=T.def.wet>.7f&&!T.roofed(b.s); float3 soil=T.def.biome==DESERT?v3(.62f,.36f,.18f):v3(.44f,.38f,.30f);
        owed[i]+=(sp>3?(soft?0:sp*9)+30:0)*dt; int k=int(owed[i]); owed[i]-=k; for(int j=0;j<k;j++){ float3 p=at+f*(Q()*.75f)+v3(Q()*.12f,.05f,Q()*.12f); if(!soft&&R()<sp*9/(sp*9+30)){ Puff q={}; q.kind=2; q.p=p; q.v=v*(.45f+.5f*R())+v3(Q()*2.4f,.6f+2.6f*R(),Q()*2.4f); q.life=.16f+.42f*R(); q.s0=.009f+.010f*R(); q.grav=9.8f; q.drag=.9f; q.col=v3(1,.50f+.25f*R(),.14f)*(16+22*R()); q.seed=R(); add(q); } else puff(p,v*.4f+v3(Q(),.7f+R(),Q()),wet?L*1.1f:soft?L*soil*2.f:L*.85f,wet?.10f:soft?.26f:.13f,1.3f+R()); }
        const float3 h=g.doll[i].p[0], hv=(h-g.doll[i].q[0])/DT; if(b.state==FALL&&length(hv)>3&&h.y<at.y+.9f&&R()<22*dt) puff(h-v3(0,.2f,0),hv*.35f+v3(Q()*.7f,.5f,Q()*.7f),soft?L*soil*2.f:L*.85f,soft?.28f:.12f,1.0f+R()*.8f); }
    void puff(float3 p,float3 v,float3 col,float a,float size){ Puff q={}; q.p=p; q.v=v; q.rot=R()*6.3f; q.spin=Q()*1.5f; q.seed=R()*9; q.life=.7f+.8f*R(); q.s0=.16f; q.s1=size; q.a=a; q.grav=.1f; q.drag=2.0f; q.col=col; add(q); }
    // bangs: metal on metal, glass, plastic
    void bangs(const Race&g,const World&w,float3 eye){ for(auto&e:g.events) if(e.rider>=0&&e.rider<int(g.b.size())){ const Body&b=g.b[e.rider]; float3 at=v3(b.x,b.y+.55f,b.z); if(length(at-eye)>150) continue; float3 r=v3(cosf(b.yaw),0,-sinf(b.yaw)), f=v3(sinf(b.yaw),0,cosf(b.yaw)); if(e.kind==HIT_RAIL) sparks(at+r*((b.d>0?1:-1)*.42f),f*b.speed*.8f,int(14+56*e.power)); if(e.kind==CLIP) sparks(at,f*b.speed*.7f,int(8+20*e.power));
        if(e.kind==HIT_CAR){ sparks(at,f*6.f,40); float3 L=lightAt(w,at); for(int i=0;i<70;i++){ Puff q={}; q.kind=2; q.p=at+v3(Q()*.5f,R()*.7f,Q()*.5f); q.v=f*(R()*9)+v3(Q()*4.5f,1.5f+4*R(),Q()*4.5f); q.life=.5f+.7f*R(); q.s0=.010f+.012f*R(); q.grav=9.8f; q.drag=.5f; q.col=L*(4+10*R()); q.seed=R(); add(q); } for(int i=0;i<10;i++) puff(at+v3(Q()*.6f,Q()*.4f,Q()*.6f),f*(R()*5)+v3(Q()*1.5f,1+R(),Q()*1.5f),L*.9f,.22f,1.6f+R()); } } }
    // Nitro, Perfect Shift & Pops-and-Bangs exhaust bursts
    float popFlash=0;
    void collected(const Race&g,float3 eye){ const auto&FL=flameList(); const FlameSpec&pf=FL[std::clamp(g.playerTune.flame,0,int(FL.size())-1)]; for(auto&e:g.events) if(e.rider>=0&&e.rider<int(g.b.size())&&(e.kind==BOOST||e.kind==PERFECT_SHIFT||e.kind==BACKFIRE)){ const Body&b=g.b[e.rider]; const float3 f=v3(sinf(b.yaw),0,cosf(b.yaw)), r=v3(f.z,0,-f.x), at=v3(b.x,b.y+.85f,b.z); if(length(at-eye)>120) continue; if(e.kind==BACKFIRE&&e.rider==0) popFlash=std::max(popFlash,.16f); const int cnt=(e.kind==BACKFIRE)?16:28; const float3 c=(e.rider==0)?(e.kind==BACKFIRE?(pf.core*.55f+pf.outer*.45f):pf.outer):v3(1,.42f,.06f); for(int i=0;i<cnt;i++){ Puff q={}; q.kind=2; q.p=at+r*(.17f+.35f*b.lean)-f*1.02f-v3(0,.40f,0); q.v=f*(b.speed*(.45f+.3f*R())-3.f)+v3(Q()*1.3f,.25f+1.1f*R(),Q()*1.3f); q.life=(e.kind==BACKFIRE?.14f:.30f)+.28f*R(); q.s0=.014f+.012f*R(); q.grav=3.5f; q.drag=1.8f; q.col=(c+v3(.18f,.12f,.08f))*(22+24*R()); q.seed=R(); add(q); } } }
    void glowing(const Race&g,std::vector<Sprite>&o,float3 eye,float t){ auto glow=[&](float3 p,float size,float3 c,float a){ o.push_back({make_float4(p,size),make_float4(c,a),simd_make_float4(0,1,1,0)}); };
        const auto&FL=flameList(); const FlameSpec&pf=FL[std::clamp(g.playerTune.flame,0,int(FL.size())-1)];
        popFlash=std::max(0.f,popFlash-1.f/60.f);
        for(size_t idx=0;idx<g.b.size();idx++){ const auto&b=g.b[idx]; if(b.state!=RIDING) continue; const float3 f=v3(sinf(b.yaw),0,cosf(b.yaw)), r=v3(f.z,0,-f.x), at=v3(b.x,b.y,b.z);
            const float flameA=std::max(std::min(1.f,b.nitro*3), (idx==0?std::min(1.f,popFlash*9.f):0.f));
            if(flameA>.02f){ const float3 c0=(idx==0)?pf.core:v3(.35f,.62f,1.f), c1=(idx==0)?pf.outer:v3(1.f,.36f,.05f); const int nf=(b.nitro>0)?7:4; for(int i=0;i<nf;i++){ const float u=i/float(std::max(1,nf-1)), w=.75f+.5f*R(); glow(at+r*(.17f+.42f*b.lean)+f*(-.98f-u*(b.nitro>0?.95f:.52f)*w)+v3(0,.44f+.04f*u,0),(.20f-.10f*u)*w,(i<2?c0:c1)*((2.5f-1.6f*u)*flameA),1); } } } }
    void sparks(float3 p,float3 v,int n){ for(int i=0;i<n;i++){ Puff q={}; q.kind=2; q.p=p+v3(Q()*.15f,R()*.2f,Q()*.15f); q.v=v*(.4f+.5f*R())+v3(Q()*3.2f,1.0f+3.5f*R(),Q()*3.2f); q.life=.25f+.55f*R(); q.s0=.014f+.012f*R(); q.grav=9.8f; q.drag=.6f; q.col=v3(1,.52f+.2f*R(),.16f)*(22+20*R()); q.seed=R(); add(q); } }
};
// everything loose in the air for one camera: clouds, sparks, rain. Used by the game and by the recorder
struct Show { Effects fx; std::vector<Sprite> spr; float rain=0; float3 last=v3(0,0,0);
    void step(const Race&g,const World&w,float dt,const Camera&c,bool cut){ const float3 eye=c.eye, move=cut||dt<1e-5f||length(eye-last)>6?v3(0,0,0):(eye-last)/dt; last=eye; if(cut) fx.all.clear(); fx.ride(g,w,dt,eye); if(dt>0){ fx.bangs(g,w,eye); fx.collected(g,eye); } fx.step(dt); spr.clear(); fx.draw(spr,c,move,std::min(dt,.02f)*.7f); fx.glowing(g,spr,eye,g.t); float in=(w.trk.def.biome==CITY&&w.trk.def.wet>.7f&&!w.trk.roofed(g.b[0].s))?1.f:0.f; rain=cut?in:rain+(in-rain)*(1-expf(-dt*5)); } };
