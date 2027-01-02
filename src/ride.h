// A ride on disk: everybody and everything on the road, 60 times a second, squeezed one second at a time.
// Versioned format: KM06 (v2 metadata + per-frame telemetry & car signals + codec tag) with full backwards-compatibility for KM03/KM04/KM05.
#pragma once
#include "race.h"
#include <compression.h>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

enum RideCodec : uint8_t { RIDE_CODEC_RAW=0, RIDE_CODEC_LZFSE=1, RIDE_CODEC_ZSTD=2 };
inline uint8_t nativeRideCodec(){
#ifdef __APPLE__
    return RIDE_CODEC_LZFSE;
#else
    return RIDE_CODEC_ZSTD;
#endif
}

struct RideHead {
    char magic[4]={'K','M','0','6'};
    int32_t body=sizeof(Body), car=sizeof(Car);
    char track[19]={};
    int8_t paint=0; // colour of our bike + 1
    int32_t laps=0;
    uint32_t seed=0;
};
static_assert(sizeof(RideHead)==40,"RideHead must stay fixed-size POD");

struct RideMetaV2 {
    uint32_t metaSize=sizeof(RideMetaV2);
    uint32_t frameExtSize=sizeof(RideFrameExtV2);
    uint8_t  codec=0; // RideCodec: 0=raw (cross-platform), 1=LZFSE (macOS), 2=ZSTD (Linux)
    uint8_t  mode=0;  // RaceMode
    uint8_t  tod=0;   // reserved / TimeOfDay
    int8_t   crew=-1; // playerCrew
    int32_t  level[5]={};          // the first five parts; the others came later and stand at the end
    int32_t  neon=0, flame=0, finish=0, vinyl=0, vinylCol=0, rimCol=0, swingarm=0, neonMode=0, rimNeon=0;
    float    gearRatio=0.f, suspStiff=0.f;
    int32_t  boostMap=1, exhaustMode=1;
    float    targetDist=0.f, startS=0.f;
    int32_t  rwActive=0, rwEdge=-1, rwDir=1;
    float    rwPos=0.f, rwLen=75.f, rwClosedLane=0.f, rwOpenLane=0.f;
    float    rwX0=0.f, rwZ0=0.f, rwX1=0.f, rwZ1=0.f, rwYaw=0.f;
    int32_t  incActive=0, incEdge=-1, incDir=1, incCarIdx=-1;
    float    incPos=0.f, incLane=0.f, incX=0.f, incZ=0.f, incYaw=0.f;
    int32_t  nos=0, exhaust=0;     // rides saved before these parts existed are 8 bytes shorter
    static constexpr uint32_t OLD=176;
};
static_assert(sizeof(RideMetaV2)==184,"RideMetaV2 must stay fixed-size POD");

inline RideMetaV2 makeRideMeta(const Race&r,uint8_t codec){
    RideMetaV2 m;
    m.codec=codec;
    m.mode=uint8_t(std::clamp(r.mode,0,MODE_COUNT-1));
    m.crew=int8_t(std::clamp(r.playerCrew,-1,CREW_COUNT-1));
    for(int i=0;i<5;i++) m.level[i]=r.playerTune.level[i];
    m.nos=r.playerTune.level[UP_NOS]; m.exhaust=r.playerTune.level[UP_EXHAUST];
    m.neon=r.playerTune.neon; m.flame=r.playerTune.flame; m.finish=r.playerTune.finish;
    m.vinyl=r.playerTune.vinyl; m.vinylCol=r.playerTune.vinylCol; m.rimCol=r.playerTune.rimCol;
    m.swingarm=r.playerTune.swingarm; m.neonMode=r.playerTune.neonMode; m.rimNeon=r.playerTune.rimNeon;
    m.gearRatio=r.playerTune.gearRatio; m.suspStiff=r.playerTune.suspStiff;
    m.boostMap=r.playerTune.boostMap; m.exhaustMode=r.playerTune.exhaustMode;
    m.targetDist=r.targetDist; m.startS=r.startS;
    m.rwActive=r.roadwork.active?1:0; m.rwEdge=r.roadwork.edge; m.rwDir=r.roadwork.dir;
    m.rwPos=r.roadwork.pos; m.rwLen=r.roadwork.len; m.rwClosedLane=r.roadwork.closedLane; m.rwOpenLane=r.roadwork.openLane;
    m.rwX0=r.roadwork.x0; m.rwZ0=r.roadwork.z0; m.rwX1=r.roadwork.x1; m.rwZ1=r.roadwork.z1; m.rwYaw=r.roadwork.yaw;
    m.incActive=r.incident.active?1:0; m.incEdge=r.incident.edge; m.incDir=r.incident.dir; m.incCarIdx=r.incident.carIdx;
    m.incPos=r.incident.pos; m.incLane=r.incident.lane; m.incX=r.incident.x; m.incZ=r.incident.z; m.incYaw=r.incident.yaw;
    return m;
}

inline Tuning tuningFromMeta(const RideMetaV2&m){
    Tuning t;
    for(int i=0;i<5;i++) t.level[i]=std::clamp(int(m.level[i]),0,3);
    t.level[UP_NOS]=std::clamp(int(m.nos),0,3); t.level[UP_EXHAUST]=std::clamp(int(m.exhaust),0,3);
    t.neon=std::clamp(int(m.neon),0,int(neonList().size())-1);
    t.flame=std::clamp(int(m.flame),0,int(flameList().size())-1);
    t.finish=std::clamp(int(m.finish),0,FINISH_COUNT-1);
    t.vinyl=std::clamp(int(m.vinyl),0,VINYL_COUNT-1);
    t.vinylCol=std::clamp(int(m.vinylCol),0,int(accentList().size())-1);
    t.rimCol=std::clamp(int(m.rimCol),0,int(accentList().size())-1);
    t.swingarm=std::clamp(int(m.swingarm),0,SWINGARM_COUNT-1);
    t.neonMode=std::clamp(int(m.neonMode),0,NEON_MODE_COUNT-1);
    t.rimNeon=std::clamp(int(m.rimNeon),0,1);
    t.gearRatio=std::clamp(m.gearRatio,-1.f,1.f);
    t.suspStiff=std::clamp(m.suspStiff,-1.f,1.f);
    t.boostMap=std::clamp(int(m.boostMap),0,BOOST_MAP_COUNT-1);
    t.exhaustMode=std::clamp(int(m.exhaustMode),0,EXHAUST_MODE_COUNT-1);
    return t;
}

inline void applyRideMeta(const RideMetaV2&m,Race&r){
    r.mode=std::clamp(int(m.mode),0,MODE_COUNT-1);
    r.roam=(r.mode==MODE_ROAM);
    r.playerCrew=std::clamp(int(m.crew),-1,CREW_COUNT-1);
    r.playerTune=tuningFromMeta(m);
    r.targetDist=m.targetDist; r.startS=m.startS;
    r.roadwork.active=(m.rwActive!=0); r.roadwork.edge=m.rwEdge; r.roadwork.dir=m.rwDir;
    r.roadwork.pos=m.rwPos; r.roadwork.len=m.rwLen; r.roadwork.closedLane=m.rwClosedLane; r.roadwork.openLane=m.rwOpenLane;
    r.roadwork.x0=m.rwX0; r.roadwork.z0=m.rwZ0; r.roadwork.x1=m.rwX1; r.roadwork.z1=m.rwZ1; r.roadwork.yaw=m.rwYaw;
    r.incident.active=(m.incActive!=0); r.incident.edge=m.incEdge; r.incident.dir=m.incDir; r.incident.carIdx=m.incCarIdx;
    r.incident.pos=m.incPos; r.incident.lane=m.incLane; r.incident.x=m.incX; r.incident.z=m.incZ; r.incident.yaw=m.incYaw;
}

struct RideWriter {
    FILE*f=nullptr; char*mem=nullptr; size_t len=0; FILE*m=nullptr; int n=0; uint8_t codec=nativeRideCodec(); std::vector<uint8_t> out;
    bool open(const std::string&p,const Race&r,int paint=0,uint8_t codecMode=nativeRideCodec()){ return open(fopen(p.c_str(),"wb"),r,paint,codecMode); }
    bool open(FILE*to,const Race&r,int paint=0,uint8_t codecMode=nativeRideCodec()){
        close(); f=to; if(!f) return false;
        codec=(codecMode==RIDE_CODEC_RAW)?RIDE_CODEC_RAW:nativeRideCodec();
        RideHead h; strncpy(h.track,r.trk->def.id.c_str(),18); h.paint=int8_t(paint+1); h.laps=r.laps; h.seed=r.seed;
        const RideMetaV2 meta=makeRideMeta(r,codec);
        fwrite(&h,sizeof h,1,f); fwrite(&meta,sizeof meta,1,f); n=0; return true;
    }
    void add(const Race&r,const std::vector<Event>&ev){ if(!f) return; if(!m) m=open_memstream(&mem,&len); r.write(m,ev,6); if(++n%60==0) flush(); }
    void flush(){
        if(!m) return; fclose(m); m=nullptr;
        if(codec==RIDE_CODEC_RAW){
            if(len){ uint32_t h[2]={uint32_t(len),uint32_t(len)}; fwrite(h,8,1,f); fwrite(mem,1,len,f); fflush(f); }
        } else {
            out.resize(len+4096);
            size_t k=compression_encode_buffer(out.data(),out.size(),(const uint8_t*)mem,len,nullptr,COMPRESSION_LZFSE);
            uint32_t h[2]={uint32_t(len),uint32_t(k)};
            if(k){ fwrite(h,8,1,f); fwrite(out.data(),1,k,f); fflush(f); }
        }
        free(mem); mem=nullptr;
    }
    void close(){ if(!f) return; flush(); fclose(f); f=nullptr; }
    ~RideWriter(){ close(); }
};

struct RideReader {
    RideHead h; RideMetaV2 meta; bool old=false, items=true; int version=5; uint8_t codec=nativeRideCodec(); long dataOffset=sizeof(RideHead);
    FILE*f=nullptr,*m=nullptr; std::vector<uint8_t> raw,zip; int riders=1;
    Tuning tuning() const { return version>=6?tuningFromMeta(meta):Tuning{}; }
    void applyMeta(Race&r) const { if(version>=6) applyRideMeta(meta,r); }
    bool open(const std::string&p){ return open(fopen(p.c_str(),"rb")); }
    bool open(FILE*from){
        if(m) fclose(m); if(f) fclose(f); m=nullptr; f=from; if(!f) return false;
        old=false; items=true; version=5; codec=nativeRideCodec(); dataOffset=sizeof(RideHead); meta={};
        char mg[4]; if(fread(mg,4,1,f)!=1) return false; rewind(f);
        if(!memcmp(mg,"KM03",4)){
            struct{ char m[4]; int32_t body,riders; char track[20]; } o;
            if(fread(&o,sizeof o,1,f)!=1||o.body!=120) return false;
            old=true; version=3; riders=o.riders; memcpy(h.track,o.track,19); h.paint=0; return true;
        }
        const bool isV6=!memcmp(mg,"KM06",4), isV5=!memcmp(mg,"KM05",4), isV4=!memcmp(mg,"KM04",4);
        if(!(isV6||isV5||isV4)) return false;
        if(fread(&h,sizeof h,1,f)!=1||h.body<int(offsetof(Body,nitro))||h.body>int(sizeof(Body))||h.car!=sizeof(Car)) return false;
        if(isV6){
            if(fread(&meta,RideMetaV2::OLD,1,f)!=1) return false;
            if(meta.metaSize<RideMetaV2::OLD||meta.metaSize>4096||meta.frameExtSize>4096) return false;
            if(meta.codec!=RIDE_CODEC_RAW&&meta.codec!=nativeRideCodec()) return false;
            if(meta.metaSize>=sizeof meta){ if(fread((char*)&meta+RideMetaV2::OLD,sizeof meta-RideMetaV2::OLD,1,f)!=1) return false; }
            else { meta.nos=meta.level[UP_TURBO]; if(meta.metaSize>RideMetaV2::OLD&&fseek(f,long(meta.metaSize-RideMetaV2::OLD),SEEK_CUR)!=0) return false; }          // turbo and bottles were one part
            if(meta.metaSize>sizeof(RideMetaV2)&&fseek(f,long(meta.metaSize-sizeof(RideMetaV2)),SEEK_CUR)!=0) return false;
            version=6; items=true; codec=meta.codec; dataOffset=long(sizeof(RideHead)+meta.metaSize);
            return true;
        }
        version=isV5?5:4; items=isV5; codec=nativeRideCodec(); dataOffset=sizeof(RideHead);
        return true;
    }
    bool next(Race&r){          // the next 1/60 s into r; false at the end
        if(old){
            r.b.resize(riders); r.doll.resize(riders); r.car.clear(); r.events.clear();
            for(auto&b:r.b){ float v[24]; int32_t i[6]; if(fread(v,sizeof v,1,f)!=1||fread(i,sizeof i,1,f)!=1) return false; b={}; memcpy((void*)&b,v,sizeof v); b.hint=i[0]; b.gear=i[1]; b.lap=i[2]; b.bike=i[3]; b.sect=i[4]; b.place=i[5]; }
            int32_t n; if(fread(&n,4,1,f)!=1||n<0||n>1000) return false;
            for(int k=0;k<n;k++){ struct{ int kind,rider; float p; } e; if(fread(&e,12,1,f)!=1) return false; r.events.push_back({e.kind,e.rider,e.p}); }
            r.t+=1/60.f; r.clock=r.b[0].lapT0; return true;
        }
        const size_t extSize=version>=6?size_t(meta.frameExtSize):0;
        for(int go=0;go<2;go++){
            if(m&&r.read(m,h.body,items,version,extSize)){ if(version>=6) applyRideMeta(meta,r); return true; }
            if(m){ fclose(m); m=nullptr; }
            uint32_t z[2]; if(fread(z,8,1,f)!=1||z[0]==0||z[0]>64u<<20||z[1]==0||z[1]>64u<<20) return false;
            raw.resize(z[0]+1);
            if(codec==RIDE_CODEC_RAW){
                if(z[0]!=z[1]||fread(raw.data(),1,z[0],f)!=z[0]) return false;
            } else {
                zip.resize(z[1]);
                if(fread(zip.data(),1,z[1],f)!=z[1]||compression_decode_buffer(raw.data(),z[0],zip.data(),z[1],nullptr,COMPRESSION_LZFSE)!=z[0]) return false;
            }
            m=fmemopen(raw.data(),z[0],"rb"); if(!m) return false;
        }
        return false;
    }
    bool seek(int picture){          // the next call of next() gives this picture (60 a second); new rides only
        if(old||picture<0||fseek(f,dataOffset,SEEK_SET)) return false;
        if(m){ fclose(m); m=nullptr; }
        for(int k=picture/60;k>0;k--){ uint32_t z[2]; if(fread(z,8,1,f)!=1||fseek(f,long(z[1]),SEEK_CUR)) return false; }
        Race r; for(int k=picture%60;k>0;k--) if(!next(r)) return false;
        return true;
    }
    ~RideReader(){ if(m) fclose(m); if(f) fclose(f); }
};

// the same, kept in memory for the replay after the race
struct Tape {
    char*p=nullptr; size_t n=0; RideWriter w;
    void roll(const Race&r,int paint){ w.open(open_memstream(&p,&n),r,paint); }
    void add(const Race&r,const std::vector<Event>&ev){ if(n<300u<<20) w.add(r,ev); }
    void stop(){ w.close(); }
    bool load(const std::string&file){ FILE*g=fopen(file.c_str(),"rb"); if(!g) return false; fseek(g,0,SEEK_END); n=size_t(ftell(g)); rewind(g); p=(char*)malloc(n+1); bool ok=fread(p,1,n,g)==n; fclose(g); return ok; }
    ~Tape(){ w.close(); free(p); }
};

// The race moves in steps, the screen shows moments between two steps: without this, slow motion stutters. u = 0: a, 1: b
inline void between(const Race&a,const Race&b,float u,Race&o){
    o=b; if(a.b.size()!=b.b.size()||a.car.size()!=b.car.size()||u>=1) return; o.t=a.t+(b.t-a.t)*u; o.clock=a.clock+(b.clock-a.clock)*u; const float C=6.2831853f; auto turn=[&](float p,float q){ return p+remainderf(q-p,C)*u; };
    o.driftAngle=a.driftAngle+(b.driftAngle-a.driftAngle)*u;
    o.rainWet=a.rainWet+(b.rainWet-a.rainWet)*u;
    o.wheelie=a.wheelie+(b.wheelie-a.wheelie)*u;
    o.stoppie=a.stoppie+(b.stoppie-a.stoppie)*u;
    o.burnout=a.burnout+(b.burnout-a.burnout)*u;
    o.shift=a.shift+(b.shift-a.shift)*u; o.fork=a.fork+(b.fork-a.fork)*u; o.shock=a.shock+(b.shock-a.shock)*u;
    o.popFlash=a.popFlash+(b.popFlash-a.popFlash)*u;
    o.pursuit.escape=a.pursuit.escape+(b.pursuit.escape-a.pursuit.escape)*u;
    o.outrunGap=a.outrunGap+(b.outrunGap-a.outrunGap)*u;
    for(size_t i=0;i<b.b.size();i++){ const Body&x=a.b[i],&y=b.b[i]; Body&z=o.b[i]; if(x.state!=y.state||hypotf(x.x-y.x,x.z-y.z)>4) continue; const float*p=(const float*)&x,*q=(const float*)&y; float*r=(float*)&z; for(size_t k=0;k<offsetof(Body,hint)/4;k++) r[k]=p[k]+(q[k]-p[k])*u;
        z.yaw=turn(x.yaw,y.yaw); z.fyaw=turn(x.fyaw,y.fyaw); z.wheel=turn(x.wheel,y.wheel); z.fph=fabsf(y.fph-x.fph)>.5f?y.fph:z.fph; if(fabsf(y.s-x.s)>50) z.s=y.s; if(y.actT<x.actT) z.actT=y.actT; if(y.stateT<x.stateT) z.stateT=y.stateT;
        if(y.state!=RIDING&&y.state!=AWAY&&i<a.doll.size()) for(int k=0;k<15;k++) o.doll[i].p[k]=a.doll[i].p[k]+(b.doll[i].p[k]-a.doll[i].p[k])*u; }
    for(size_t i=0;i<b.car.size();i++){ const Car&x=a.car[i],&y=b.car[i]; Car&z=o.car[i]; if(x.model!=y.model||hypotf(x.x-y.x,x.z-y.z)>4) continue; const float*p=(const float*)&x,*q=(const float*)&y; float*r=(float*)&z; for(size_t k=0;k<offsetof(Car,model)/4;k++) r[k]=p[k]+(q[k]-p[k])*u; z.yaw=turn(x.yaw,y.yaw); z.wheel=turn(x.wheel,y.wheel); if(fabsf(y.s-x.s)>50) z.s=y.s; }
}
