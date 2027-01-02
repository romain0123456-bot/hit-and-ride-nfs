// The fast roads of the real Nice, in three dimensions: voie Mathis on its viaduct, its ramps, the Malraux tunnel. Reads assets/nice/voies.map, which tools/nice/build_ways.py writes.
// The town itself is flat to the code: one height for a place. Here a place can have several, so every question also says at which height one is.
#pragma once
#include "math.h"
#include "nicemap.h"

struct NiceWays {
    struct Point { float3 p; float half, ground, s; bool tunnel; };     // ground = the land below or above it; s = metres from the start
    struct Way { std::vector<Point> at; int lanes; bool openA,openB,ramp,turn; };                                // open = the end meets a street
    struct Hit { int way=-1,seg=0; float h=-1e9f,side=0,half=0,s=0; float2 dir; };                               // side = metres to the right of the centre line
    std::vector<Way> ways; std::vector<float2> pillars;
    static constexpr float STEP_UP=.55f, WALL=.90f;                     // what a wheel climbs; how high the parapets stand

    bool load(const std::string& file,const NiceMap& land);
    bool find(float x,float z,float y,float up,float down,Hit& out) const;                                       // the highest road from y-down to y+up
    float stand(float x,float z,float y,float land) const;              // what carries a wheel at height y; land = the height of the town there
    bool on(float x,float z,float y,Hit* out=nullptr) const;            // on the carriageway, or in the air just above it
    bool collide(float& x,float& z,float y,float r,float2& n,float& pen,bool& aloft) const;                      // parapets, tunnel walls, pillars; aloft = the houses below do not matter
    bool parapet(const Way& w,size_t i,float sd) const;                 // is there one here, or does another road begin
    bool beside(const Way& w,float2 p,float y,float2 d) const;          // does another road, one may ride on to, lie at this place
    bool near(float x,float z,float pad) const;                         // any fast road above, below or through this place
    float carve(float x,float z,float land) const;                      // the land mesh, out of the way of roads in a cutting or a tunnel
private:
    float x0=0,z0=0; int nx=0,nz=0; static constexpr float CELL=16; std::vector<std::vector<uint32_t>> cell; std::vector<std::vector<int>> post;
    template<class F> void each(float x,float z,F&& f) const;
};
const NiceWays* niceWays();                                             // nullptr when the file is missing

#ifdef NICEMAP_CODE
bool NiceWays::load(const std::string& file,const NiceMap& land){
    FILE*f=fopen(file.c_str(),"rb"); if(!f) return false; char tag[4]; uint32_t n=0; bool ok=fread(tag,1,4,f)==4&&!memcmp(tag,"VOIE",4)&&fread(&n,4,1,f)==1&&n<1000;
    for(uint32_t k=0;ok&&k<n;k++){ uint32_t h[3]; if(fread(h,4,3,f)!=3||h[0]<2||h[0]>100000){ ok=false; break; } Way w; w.openA=h[1]&1; w.openB=h[1]&2; w.ramp=h[1]&4; w.turn=h[1]&8; w.lanes=int(h[2]);
        for(uint32_t i=0;i<h[0];i++){ float v[5]; if(fread(v,4,5,f)!=5){ ok=false; break; } w.at.push_back({v3(v[0],v[2],v[1]),v[3],0,0,v[4]>.5f}); } ways.push_back(std::move(w)); }
    fclose(f); if(!ok||ways.empty()) return false;
    for(auto& w:ways){
        const size_t N=w.at.size(); for(size_t i=1;i<N;i++) w.at[i].s=w.at[i-1].s+hypotf(w.at[i].p.x-w.at[i-1].p.x,w.at[i].p.z-w.at[i-1].p.z); const float L=w.at[N-1].s;
        std::vector<float> lift(N,0);
        for(size_t i=0;i<N;i++){ auto&q=w.at[i]; const auto&a=w.at[i?i-1:0],&b=w.at[std::min(N-1,i+1)]; const float2 d=simd_normalize(simd_make_float2(b.p.x-a.p.x,b.p.z-a.p.z)); q.ground=land.height(q.p.x,q.p.z); float top=-1e9f; for(float s:{-1.f,-.5f,0.f,.5f,1.f}) top=std::max(top,land.height(q.p.x+d.y*q.half*s,q.p.z-d.x*q.half*s)); const float need=top+.10f-q.p.y; if(!q.tunnel&&need>0&&need<1.7f) lift[i]=need; }
        for(int pass=0;pass<8;pass++){ auto o=lift; for(size_t i=0;i<N;i++) lift[i]=std::max(o[i],.5f*(o[i?i-1:0]+o[std::min(N-1,i+1)])); }
        for(size_t i=0;i<N;i++){ auto&q=w.at[i]; q.p.y+=lift[i]; float k=1; if(w.openA) k=std::min(k,sstep(0,18,q.s)); if(w.openB) k=std::min(k,sstep(0,18,L-q.s)); q.p.y=lerpf(q.ground+.045f,q.p.y,k); }
    }
    float X1=-1e9f,Z1=-1e9f; x0=z0=1e9f; for(auto&w:ways) for(auto&q:w.at){ x0=std::min(x0,q.p.x-24); z0=std::min(z0,q.p.z-24); X1=std::max(X1,q.p.x+24); Z1=std::max(Z1,q.p.z+24); }
    nx=int((X1-x0)/CELL)+1; nz=int((Z1-z0)/CELL)+1; cell.resize(size_t(nx)*nz); post.resize(size_t(nx)*nz);
    auto into=[&](float2 lo,float2 hi,auto&& put){ for(int j=std::max(0,int((lo.y-z0)/CELL));j<=std::min(nz-1,int((hi.y-z0)/CELL));j++) for(int i=std::max(0,int((lo.x-x0)/CELL));i<=std::min(nx-1,int((hi.x-x0)/CELL));i++) put(size_t(j)*nx+i); };
    for(size_t k=0;k<ways.size();k++) for(size_t i=0;i+1<ways[k].at.size();i++){ const auto&a=ways[k].at[i],&b=ways[k].at[i+1]; const float r=std::max(a.half,b.half)+4; const float2 p=simd_make_float2(a.p.x,a.p.z),q=simd_make_float2(b.p.x,b.p.z); into(simd_min(p,q)-r,simd_max(p,q)+r,[&](size_t c){ cell[c].push_back(uint32_t(k<<20|i)); }); }
    // two tubes side by side leave room for the wall between them
    for(auto& w:ways) for(auto& q:w.at) if(q.tunnel) each(q.p.x,q.p.z,[&](const Hit&h){ if(h.way!=int(&w-&ways[0])&&fabsf(h.side)>2) q.half=std::min(q.half,fabsf(h.side)*.5f-.30f); });
    // where a ramp lies on the road it joins, it has the height of that road, and takes its own again within 60 m
    for(int turn=0;turn<2;turn++) for(auto& w:ways){ if(turn?!w.turn:!w.ramp) continue; const int me=int(&w-&ways[0]); const size_t N=w.at.size(); std::vector<float> off(N,0); std::vector<char> own(N,1);
        for(size_t i=0;i<N;i++){ auto&q=w.at[i]; float best=1e9f; each(q.p.x,q.p.z,[&](const Hit&h){ const auto&o=ways[size_t(h.way)]; if(h.way==me||o.ramp||o.turn||fabsf(h.h-q.p.y)>2.6f) return; const float gap=fabsf(h.side)-h.half-q.half; if(gap<.3f&&fabsf(h.side)<best){ best=fabsf(h.side); off[i]=h.h-q.p.y; own[i]=0; } }); }
        const auto raw=off; for(size_t i=0;i<N;i++) if(own[i]){ float far=1e9f; for(size_t j=0;j<N;j++) if(!own[j]&&fabsf(w.at[i].s-w.at[j].s)<far){ far=fabsf(w.at[i].s-w.at[j].s); off[i]=raw[j]; } const float L=w.at[N-1].s; float k=1-sstep(0,60,far); if(far>1e8f) k=0; if(w.openA) k*=sstep(0,18,w.at[i].s); if(w.openB) k*=sstep(0,18,L-w.at[i].s); off[i]*=k; }
        for(size_t i=0;i<N;i++) w.at[i].p.y+=off[i]; }
    // a pillar every 30 m under the bridges, never in the middle of a street
    for(auto& w:ways){ float last=-20; for(size_t i=2;i+2<w.at.size();i++){ const auto&q=w.at[i]; if(q.tunnel||q.p.y-q.ground<3.6f||q.s-last<28) continue; if(land.tarmac(q.p.x,q.p.z)<1.3f) continue; const float2 at=simd_make_float2(q.p.x,q.p.z); Hit low; bool taken=find(at.x,at.y,q.p.y-2.4f,0,40,low); for(auto&o:pillars) taken|=simd_distance(o,at)<9; if(taken) continue; last=q.s; into(at-2,at+2,[&](size_t c){ post[c].push_back(int(pillars.size())); }); pillars.push_back(at); } }
    return true;
}
template<class F> void NiceWays::each(float x,float z,F&& f) const {
    const int i=int(floorf((x-x0)/CELL)),j=int(floorf((z-z0)/CELL)); if(i<0||j<0||i>=nx||j>=nz) return; const auto&l=cell[size_t(j)*nx+i];
    for(size_t a=0;a<l.size();){ const uint32_t k=l[a]>>20; float best=1e18f; Hit h; for(;a<l.size()&&l[a]>>20==k;a++){ const uint32_t i2=l[a]&0xFFFFF; const auto&p=ways[k].at[i2],&q=ways[k].at[i2+1]; const float2 o=simd_make_float2(p.p.x,p.p.z),e=simd_make_float2(q.p.x,q.p.z)-o,v=simd_make_float2(x,z)-o; const float l2=std::max(1e-6f,simd_dot(e,e)),u=std::clamp(simd_dot(v,e)/l2,0.f,1.f); const float2 r=v-e*u; const float d=simd_dot(r,r); if(d<best){ best=d; h.way=int(k); h.seg=int(i2); h.h=lerpf(p.p.y,q.p.y,u); h.half=lerpf(p.half,q.half,u); h.s=lerpf(p.s,q.s,u); h.dir=e/sqrtf(l2); h.side=sqrtf(d)*(r.x*h.dir.y-r.y*h.dir.x<0?-1:1); } }
        if(h.way>=0) f(h); }
}
bool NiceWays::find(float x,float z,float y,float up,float down,Hit& out) const { bool any=false; each(x,z,[&](const Hit&h){ if(fabsf(h.side)<=h.half&&h.h<=y+up&&h.h>=y-down&&(!any||h.h>out.h)){ out=h; any=true; } }); return any; }
float NiceWays::stand(float x,float z,float y,float land) const { Hit h; if(!find(x,z,y,STEP_UP,1e9f,h)) return land; if(y-h.h<1.2f) return h.h; return land<=y+STEP_UP+.6f?std::max(h.h,land):h.h; }
bool NiceWays::on(float x,float z,float y,Hit* out) const { Hit h; if(!find(x,z,y,STEP_UP,6,h)) return false; if(out) *out=h; return true; }
bool NiceWays::near(float x,float z,float pad) const { bool any=false; each(x,z,[&](const Hit&h){ any|=fabsf(h.side)<h.half+std::min(pad,4.f); }); return any; }
bool NiceWays::beside(const Way& w,float2 p,float y,float2 d) const { bool open=false; const int me=int(&w-&ways[0]); each(p.x,p.y,[&](const Hit&h){ if(h.way!=me&&fabsf(h.side)<h.half-.1f&&fabsf(h.h-y)<1.3f&&(simd_dot(h.dir,d)>-.3f||w.turn||ways[size_t(h.way)].turn)) open=true; }); return open; }
bool NiceWays::parapet(const Way& w,size_t i,float sd) const {
    const size_t N=w.at.size(); const auto&q=w.at[i]; if((w.openA&&q.s<9)||(w.openB&&w.at[N-1].s-q.s<9)) return false; const auto&a=w.at[i?i-1:0],&b=w.at[std::min(N-1,i+1)]; const float2 d=simd_normalize(simd_make_float2(b.p.x-a.p.x,b.p.z-a.p.z)),r=simd_make_float2(d.y,-d.x);
    return !beside(w,simd_make_float2(q.p.x,q.p.z)+r*(sd*(q.half+.45f)),q.p.y,d);
}
bool NiceWays::collide(float& x,float& z,float y,float r,float2& n,float& pen,bool& aloft) const {
    bool hit=false; aloft=false; n=simd_make_float2(0,0); pen=0; auto push=[&](float2 d,float by){ x+=d.x*by; z+=d.y*by; if(!hit||by>pen){ n=d; pen=by; } hit=true; };
    Hit h; if(on(x,z,y,&h)){
        const auto&w=ways[size_t(h.way)]; const auto&q=w.at[size_t(h.seg)]; aloft=true; const float lim=h.half-r-.05f, sd=h.side<0?-1:1;
        bool room=false; each(x,z,[&](const Hit&k){ room|=fabsf(k.side)<=k.half-r-.05f&&k.h<y+STEP_UP&&k.h>y-WALL-.3f; });
        const float2 out=simd_make_float2(h.dir.y,-h.dir.x)*sd; const bool end=(w.openA&&h.s<9)||(w.openB&&w.at.back().s-h.s<9);
        // the opening towards another road counts only where that road really lies: between two points of the line it may be over already
        if(!room&&fabsf(h.side)>lim&&y-h.h<WALL+.2f&&(q.tunnel||parapet(w,size_t(h.seg),sd)||(!end&&!beside(w,simd_make_float2(x,z)+out*(h.half+.45f-fabsf(h.side)),h.h,h.dir)))) push(simd_make_float2(-h.dir.y,h.dir.x)*sd,fabsf(h.side)-lim);
        return hit;
    }
    // from below or from the side: the flank of a ramp, where there is no room to ride under it
    Hit low; bool in=false; each(x,z,[&](const Hit&k){ if(fabsf(k.side)<k.half+r+.25f&&k.h>y+STEP_UP&&k.h<y+2.9f&&!ways[size_t(k.way)].at[size_t(k.seg)].tunnel&&(!in||k.h<low.h)){ low=k; in=true; } });
    if(in){ const float sd=low.side<0?-1:1; push(simd_make_float2(low.dir.y,-low.dir.x)*sd,std::min(.5f,low.half+r+.25f-fabsf(low.side))); }
    // the parapet, for whoever comes at it from outside at the height of the road
    const int i=int(floorf((x-x0)/CELL)),j=int(floorf((z-z0)/CELL)); if(i>=0&&j>=0&&i<nx&&j<nz) for(int k:post[size_t(j)*nx+i]){ const float2 o=simd_make_float2(x,z)-pillars[size_t(k)]; const float l=simd_length(o),R=r+.85f; if(l<R) push(l>1e-3f?o/l:simd_make_float2(1,0),R-l); }
    return hit;
}
float NiceWays::carve(float x,float z,float land) const { float o=land; each(x,z,[&](const Hit&h){ const auto&w=ways[size_t(h.way)]; if(fabsf(h.side)<h.half+(w.at[size_t(h.seg)].tunnel?3.1f:1.7f)&&land>h.h-.30f) o=std::min(o,h.h-.30f); }); return o; }
const NiceWays* niceWays(){ static const NiceWays*w=[]()->const NiceWays*{ const NiceMap*m=niceMap(); if(!m) return nullptr; for(std::string f:{niceFolder,std::string("assets"),std::string("../../assets"),std::string("../assets")}){ auto*n=new NiceWays; if(n->load(f+"/nice/voies.map",*m)) return n; delete n; } fprintf(stderr,"assets/nice/voies.map is missing or damaged\n"); return nullptr; }(); return w; }
#endif
