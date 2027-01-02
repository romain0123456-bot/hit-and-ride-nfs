// Real bangs for the exhausts (tools/bang_voice.py): four for every kit of exhaust.h, and behind them the small pops of a silencer.
// Read once before the sound starts, then only played. Without the file the bangs are calculated (moto_fx.h).
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

struct BangBank {
    struct Clip { int at=0, n=0; };
    std::vector<float> d; std::vector<Clip> clip; int small=0;          // small = the first of the little pops
    bool load(const std::string& file){
        if(!clip.empty()) return true;
        FILE*f=fopen(file.c_str(),"rb"); if(!f) return false;
        char tag[4]; uint32_t h[2]={}; bool ok=fread(tag,4,1,f)==1&&!memcmp(tag,"BNG1",4)&&fread(h,4,2,f)==2&&h[1]>=28&&h[1]<h[0]&&h[0]<=64;
        std::vector<Clip> c; std::vector<float> all;
        for(uint32_t k=0;ok&&k<h[0];k++){ uint32_t n=0; ok=fread(&n,4,1,f)==1&&n>64&&n<96000; if(!ok) break;
            std::vector<int16_t> s(n); ok=fread(s.data(),2,n,f)==n; c.push_back({int(all.size()),int(n)}); for(int16_t x:s) all.push_back(x/32768.f); }
        fclose(f); if(!ok){ fprintf(stderr,"cannot use %s\n",file.c_str()); return false; }
        d=std::move(all); clip=std::move(c); small=int(h[1]); return true;
    }
    const Clip* bang(int kit,int which) const { return clip.empty()?nullptr:&clip[size_t((kit<0?0:kit>6?6:kit)*4+(which&3))]; }
    const Clip* pop(int which) const { return clip.empty()?nullptr:&clip[size_t(small+which%(int(clip.size())-small))]; }
    float at(const Clip& c,float p) const { const int i=int(p); if(i<0||i+1>=c.n) return 0; const float u=p-i; return d[size_t(c.at+i)]*(1-u)+d[size_t(c.at+i+1)]*u; }
};
inline BangBank bangBank;
