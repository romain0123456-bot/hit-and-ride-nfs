// Real knocks and crashes for the bike hitting things (tools/hit_voice.py): several of each kind, and the slide of a bike on its side.
// Read once before the sound starts, then only played. Without the file the knocks are calculated (sound.mm).
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

enum { HIT_GRAZE, HIT_WALL, HIT_WALL_HARD, HIT_METAL, HIT_METAL_HARD, HIT_WOOD, HIT_WOOD_HARD, HIT_BODYWORK, HIT_BODYWORK_HARD, HIT_BUMP, HIT_FALL, HIT_SLIDE, HIT_KINDS };          // bodywork = a car

struct HitBank {
    struct Clip { int at=0, n=0; };
    std::vector<float> d; std::vector<Clip> clip[HIT_KINDS];
    bool ready() const { return !d.empty(); }
    bool load(const std::string& file){
        if(ready()) return true;
        FILE*f=fopen(file.c_str(),"rb"); if(!f) return false;
        char tag[4]; uint32_t kinds=0; bool ok=fread(tag,4,1,f)==1&&!memcmp(tag,"HIT1",4)&&fread(&kinds,4,1,f)==1&&kinds==HIT_KINDS;
        std::vector<Clip> c[HIT_KINDS]; std::vector<float> all;
        for(int k=0;ok&&k<HIT_KINDS;k++){ uint32_t m=0; ok=fread(&m,4,1,f)==1&&m>0&&m<=8;
            for(uint32_t v=0;ok&&v<m;v++){ uint32_t n=0; ok=fread(&n,4,1,f)==1&&n>64&&n<192000; if(!ok) break;
                std::vector<int16_t> s(n); ok=fread(s.data(),2,n,f)==n; c[k].push_back({int(all.size()),int(n)}); for(int16_t x:s) all.push_back(x/32768.f); } }
        fclose(f); if(!ok){ fprintf(stderr,"cannot use %s\n",file.c_str()); return false; }
        d=std::move(all); for(int k=0;k<HIT_KINDS;k++) clip[k]=std::move(c[k]); return true;
    }
    float at(const Clip& c,float p) const { const int i=int(p); if(i<0||i+1>=c.n) return 0; const float u=p-i; return d[size_t(c.at+i)]*(1-u)+d[size_t(c.at+i+1)]*u; }
    float around(const Clip& c,float p) const { const int i=int(p)%c.n; const float u=p-int(p); return d[size_t(c.at+i)]*(1-u)+d[size_t(c.at+(i+1)%c.n)]*u; }          // for a loop
};
inline HitBank hitBank;
