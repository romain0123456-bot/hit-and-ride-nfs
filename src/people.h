// The people of the town, ready-made by tools/bake_people.py: every person at every moment, near and far, all wearing one picture.
#pragma once
#include "assets.h"
#include "promenade.h"
#include <algorithm>
#include <cstring>

struct People {
    static constexpr float FINE_UP_TO=22.f;              // metres up to which the finer person is drawn
    std::vector<Mesh> mesh;                              // [frame*2 + far], frame as Stroll::sample gives it
    float stride[Stroll::styles]={};
    const Mesh& at(int frame,bool far) const { return mesh[size_t(frame)*2+size_t(far)]; }

    // the file: "PPL1", persons, moments of a walk, finenesses; per person the stride, per fineness vertices and indices,
    // places on the picture, indices, then per moment positions (mm, int16) and normals (int8)
    void load(id<MTLDevice> d,id<MTLCommandQueue> q,const std::string&root){
        const std::string file=root+"/assets/people/people.bin"; std::vector<uint8_t> b;
        if(FILE*f=fopen(file.c_str(),"rb")){ fseek(f,0,SEEK_END); b.resize(size_t(ftell(f))); fseek(f,0,SEEK_SET); if(fread(b.data(),1,b.size(),f)!=b.size()) b.clear(); fclose(f); }
        size_t at_=0; bool good=b.size()>16&&!memcmp(b.data(),"PPL1",4);
        auto take=[&](void*to,size_t n){ if(!good||at_+n>b.size()){ good=false; memset(to,0,n); return; } memcpy(to,b.data()+at_,n); at_+=n; };
        char magic[4]; uint32_t persons=0,moments=0,fine=0; take(magic,4); take(&persons,4); take(&moments,4); take(&fine,4);
        if(!good||persons!=Stroll::styles||moments!=Stroll::walk||fine!=2){ fprintf(stderr,"cannot read %s: run tools/bake_people.py\n",file.c_str()); exit(1); }
        const id<MTLTexture> picture=loadTex(d,q,root+"/assets/people/atlas.png",true);
        mesh.assign(size_t(persons)*Stroll::poses*2,Mesh{});
        for(uint32_t who=0;who<persons;who++){
            take(&stride[who],4);
            for(int far=0;far<2;far++){
                uint32_t nv=0,ni=0; take(&nv,4); take(&ni,4); if(!good||nv>65536||ni>100000){ good=false; break; }
                std::vector<uint16_t> uv(size_t(nv)*2), idx(ni); take(uv.data(),uv.size()*2); take(idx.data(),idx.size()*2);
                Geo g; g.v.assign(nv,Vtx{}); g.i.assign(idx.begin(),idx.end()); for(auto i:g.i) if(i>=nv){ good=false; break; }
                for(uint32_t k=0;k<nv;k++){ Vtx&v=g.v[k]; v.uv={uv[k*2]/65535.f,uv[k*2+1]/65535.f}; v.col={255,255,255,255}; v.mr={0,205,0,0}; }
                std::vector<int16_t> p(size_t(nv)*3); std::vector<int8_t> n(size_t(nv)*3);
                for(int m=0;m<Stroll::poses&&good;m++){
                    take(p.data(),p.size()*2); take(n.data(),n.size());
                    for(uint32_t k=0;k<nv;k++){ Vtx&v=g.v[k]; v.p={p[k*3]*.001f,p[k*3+1]*.001f,p[k*3+2]*.001f}; v.n={n[k*3]/127.f,n[k*3+1]/127.f,n[k*3+2]/127.f}; }
                    Mesh x=upload(d,g); x.base=picture; mesh[(size_t(who)*Stroll::poses+m)*2+far]=x;
                }
            }
        }
        if(!good){ fprintf(stderr,"cannot read %s: run tools/bake_people.py\n",file.c_str()); exit(1); }
    }
};
