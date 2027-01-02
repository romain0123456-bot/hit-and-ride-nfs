// Nice at 1:1, as measured by IGN: streets, junctions, kerbs, houses, ground. Reads assets/nice/nice.map, which tools/nice/build_map.py writes.
// Only citygrid.cpp includes this together with NICEMAP_CODE; everybody else sees the data and the questions one can ask it.
#pragma once
#include "shared.h"
#include <cstdint>
#include <string>
#include <vector>

// The middle of avenue Jean Médecin, from the foot of Place Masséna to avenue Thiers, and the two ends of the drift loop before the station
// (see nicefastway.h). No tree stands in the lanes laid along them.
static const float NICE_AVENUE[][2]={{292,-110},{250,-19},{208,72},{188,117},{146,208},{104,299},{62,390},{20,481},{-21,571},{-63,662},{-70,678}};
static const float NICE_PARVIS[][2]={{-360.4f,546.9f},{-246.f,616.6f},{-252.2f,626.8f},{-366.6f,557.1f}};
// The two trams waiting in the middle of avenue Jean Médecin: from and to (see nicefastdecor.h).
static const float NICE_TRAMS[][4]={{141.5f,217.2f,127.f,247.6f},{55.5f,404.f,41.6f,434.5f}};
// What the fast town of missions 13 to 16 plants in the ground (drawn by nicefastdecor.h, met by NiceMap::collide): kind 0 = the feet of the
// arches of avenue Jean Médecin, two by two; 1 = the cypresses before the Russian cathedral; 2 = the light posts of the station.
struct NicePost { float x,z,r; int kind; };
inline const std::vector<NicePost>& niceFastPosts(){
    static const std::vector<NicePost> posts=[]{
        std::vector<NicePost> o; float run=0,next=30;
        for(int i=0;i<10;i++){ const float dx=NICE_AVENUE[i+1][0]-NICE_AVENUE[i][0],dz=NICE_AVENUE[i+1][1]-NICE_AVENUE[i][1],len=hypotf(dx,dz);
            for(;next<=run+len;next+=34){ const float u=(next-run)/len,x=NICE_AVENUE[i][0]+dx*u,z=NICE_AVENUE[i][1]+dz*u;
                for(float side:{-12.f,12.f}) o.push_back({x-dz/len*side,z+dx/len*side,.16f,0}); }
            run+=len; }
        const float dx=20/88.29f,dz=86/88.29f;          // avenue Nicolas II, towards the door
        for(float side:{-7.5f,7.5f}) for(float s=10;s<76;s+=7.5f) o.push_back({-996+dx*s-dz*side,436+dz*s+dx*side,.6f,1});
        for(int k=0;k<5;k++){ const float s=10.f+26.f*k; o.push_back({-357+.854f*s-.520f*18,549+.520f*s+.854f*18,.12f,2}); }
        return o;
    }();
    return posts;
}
static const float NICE_GATE[][4]={{-981.1f,515.0f,-988.5f,516.7f},{-974.5f,513.4f,-967.1f,511.7f}};          // the railing on both sides of the cathedral's gate
struct NiceMap {
    static constexpr double LON0=7.2660, LAT0=43.6990;
    static float2 world(double lon,double lat){                          // where a place on Earth is in the game, metres
        const double s=sin(LAT0*M_PI/180), e2=.00669438002290, a=6378137.0, w=1-e2*s*s;
        return simd_make_float2(float((lon-LON0)*M_PI/180*a/sqrt(w)*cos(LAT0*M_PI/180)),float((lat-LAT0)*M_PI/180*a*(1-e2)/(w*sqrt(w))));
    }
    enum Kind { ROAD=0, JUNCTION=1, PEDESTRIAN=2, WALK=3 };
    enum Ground { PAVED=0, GREEN=1, PEBBLES=2, ROCK=3 };
    struct Node { float x,z; bool gate; };                              // gate = the street goes on, the map does not
    struct Edge { int a,b,name; float half,trimA,trimB; int lanes,importance; bool oneway,pedestrian,dual,round; std::vector<float2> pts; };
    struct RoadVtx { int16_t x,z; uint16_t edge,s; int16_t d; uint16_t kind; };                                  // centimetres from the corner of the tile; s, d = along and across the street
    struct Tile { float x,z; std::vector<RoadVtx> v; std::vector<uint16_t> far,near; };                          // far = tarmac, near = pavements
    struct Side { float2 a,b; float low; uint8_t street; bool hidden; };                                         // a wall, seen from outside a is on the left; low = where it comes out above the house next door
    struct House { float2 c; float lo,top,rise; int floors,nature,use; bool near; int side0,sides; std::vector<float2> roof; std::vector<uint8_t> up; std::vector<uint16_t> tri; };
    struct Tree { float x,z; int kind; };                                                                       // 0 broad, 1 pine, 2 palm, 3 plane tree of an avenue
    std::vector<Node> nodes; std::vector<Edge> edges; std::vector<std::string> names; std::vector<Tile> tiles; std::vector<std::vector<float2>> kerbs;
    std::vector<Side> sides; std::vector<House> houses; std::vector<Tree> trees; std::vector<float2> lap, area;
    std::vector<std::pair<float2,float2>> rails;                        // the railing between the Promenade and the beach

    bool load(const std::string& file);
    float height(float x,float z) const;                                // the ground; tarmac lies on it, pavements stand 15 cm above it
    int ground(float x,float z) const;
    float tarmac(float x,float z) const;                                // metres from the kerb, negative on the carriageway; 50 = far from any
    bool carriageway(float x,float z) const;                            // is the street drawn as tarmac here
    bool clear(float x,float z,float r) const;                          // no tarmac within r: room for a tree or a flower bed
    float walkway(float x,float z) const;                               // metres from the edge of a pedestrian street, negative on it; 50 = far from any
    float street(float x,float z,int*edge,float2*closest,bool riding=false) const;          // distance to the nearest centre line
    bool collide(float&x,float&z,float r,float2&n,float&pen,int*matter=nullptr) const;     // houses, water, the end of the map, trees of the avenues; matter = what pushed hardest
    bool inHouse(float x,float z) const;
    float wallAt(float x,float z,float2&n) const;
    bool inside(float x,float z) const;
    float outside(float x,float z,float2&out) const;                    // metres beyond the edge of where one can ride, negative inside (only exact near it); out = which way is out
    bool onCoast(float x,float z) const;                                // beyond the town: along the coast road and on the heights, where the map is nothing but the road and its edges
    std::vector<std::pair<float2,float2>> brim;                         // that edge: the world is on the left of every piece
private:
    struct Grid {                                                       // what is near every square of the town
        float x0=0,z0=0,cell=16; int nx=0,nz=0; std::vector<uint32_t> start,item; std::vector<std::pair<uint32_t,uint32_t>> want;
        void open(float X0,float Z0,float X1,float Z1,float c){ x0=X0; z0=Z0; cell=c; nx=int((X1-X0)/c)+1; nz=int((Z1-Z0)/c)+1; }
        void add(float2 lo,float2 hi,uint32_t k){ const int a=std::max(0,int((lo.x-x0)/cell)),b=std::min(nx-1,int((hi.x-x0)/cell)),c=std::max(0,int((lo.y-z0)/cell)),d=std::min(nz-1,int((hi.y-z0)/cell)); if(hi.x<x0||hi.y<z0) return; for(int j=c;j<=d;j++) for(int i=a;i<=b;i++) want.push_back({uint32_t(j*nx+i),k}); }
        void close(){ start.assign(size_t(nx)*nz+1,0); for(auto&w:want) start[w.first+1]++; for(size_t i=1;i<start.size();i++) start[i]+=start[i-1]; item.resize(want.size()); auto at=start; for(auto&w:want) item[at[w.first]++]=w.second; want.clear(); want.shrink_to_fit(); }
        int cellOf(float x,float z) const { const int i=int(floorf((x-x0)/cell)),j=int(floorf((z-z0)/cell)); return i<0||j<0||i>=nx||j>=nz?-1:j*nx+i; }
    };
    struct Seg { float2 a,b; uint32_t edge; };
    struct Face { float2 p[3]; };                                       // a triangle of drawn carriageway
    Grid kerbAt,roadAt,walkAt,farAt,sideAt,trunkAt,railAt,faceAt,brimAt; std::vector<uint8_t> brimIn; std::vector<Seg> kerbSeg,roadSeg; std::vector<Face> face;
    float gx=0,gz=0,gs=4; int gnx=0,gnz=0; std::vector<float> land; std::vector<uint8_t> kind; float fs=16; int fn=0; std::vector<float> wide;
};
const NiceMap* niceMap();                                               // nullptr when the file is missing
void setNiceFolder(const std::string& assets);                          // called once, before the first question

#ifdef NICEMAP_CODE
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"
#include "../third_party/stb_image.h"                                   // for its zlib reader
#pragma clang diagnostic pop
#include <cstdio>
#include <cstring>
#include <map>

namespace {
struct Bytes { std::vector<uint8_t> b; size_t at=0; template<class T> T get(){ T v; if(at+sizeof v>b.size()) return T{}; memcpy(&v,&b[at],sizeof v); at+=sizeof v; return v; } float cm(){ return get<int32_t>()*.01f; } size_t left() const { return b.size()-at; }
    template<class T> void read(std::vector<T>&to,size_t n){ if(at+n*sizeof(T)>b.size()) n=0; to.resize(n); if(n) memcpy(to.data(),&b[at],n*sizeof(T)); at+=n*sizeof(T); } };
std::vector<float> undelta(Bytes&f,int nx,int nz){ std::vector<int16_t> d; f.read(d,size_t(nx)*nz); std::vector<float> o(size_t(nx)*nz,0); if(d.size()!=o.size()) return o; int first=0; for(int j=0;j<nz;j++){ first+=d[size_t(j)*nx]; int v=first; o[size_t(j)*nx]=v*.01f; for(int i=1;i<nx;i++){ v+=d[size_t(j)*nx+i]; o[size_t(j)*nx+i]=v*.01f; } } return o; }
}

bool NiceMap::load(const std::string& file){
    FILE*f=fopen(file.c_str(),"rb"); if(!f) return false;
    std::map<std::string,Bytes> B; char tag[5]={}; uint32_t z[2];
    bool ok=fread(tag,1,4,f)==4&&!memcmp(tag,"NICE",4)&&fread(z,4,1,f)==1&&z[0]==1;
    while(ok&&fread(tag,1,4,f)==4&&fread(z,4,2,f)==2){
        if(z[0]>64u<<20||z[1]>64u<<20){ ok=false; break; }
        std::vector<char> zip(z[1]); Bytes b; b.b.resize(z[0]);
        ok=fread(zip.data(),1,z[1],f)==z[1]&&stbi_zlib_decode_buffer((char*)b.b.data(),int(z[0]),zip.data(),int(z[1]))==int(z[0]); B[tag]=std::move(b);
    }
    fclose(f); for(const char*k:{"NODE","NAME","EDGE","LINE","LAND","KIND","WIDE","ROAD","KERB","HOUS","TREE","LOOP","AREA"}) ok=ok&&B.count(k); if(!ok) return false;
    { Bytes&b=B["NODE"]; while(b.left()>=12){ Node n; n.x=b.cm(); n.z=b.cm(); n.gate=b.get<int32_t>()!=0; nodes.push_back(n); } }
    { Bytes&b=B["NAME"]; std::string s; for(uint8_t c:b.b) if(c) s+=char(c); else { names.push_back(s); s.clear(); } }
    { Bytes&b=B["EDGE"],&l=B["LINE"]; while(b.left()>=22){ Edge e; e.a=int(b.get<uint32_t>()); e.b=int(b.get<uint32_t>()); e.name=b.get<uint16_t>(); const int n=b.get<uint16_t>(); e.half=b.get<uint16_t>()*.01f; e.trimA=b.get<uint16_t>()*.01f; e.trimB=b.get<uint16_t>()*.01f; e.lanes=b.get<uint8_t>(); e.importance=b.get<uint8_t>(); const int k=b.get<uint8_t>(); b.get<uint8_t>(); e.oneway=k&1; e.pedestrian=k&2; e.dual=k&4; e.round=k&8; for(int i=0;i<n;i++){ const float x=l.cm(),y=l.cm(); e.pts.push_back(simd_make_float2(x,y)); } edges.push_back(std::move(e)); } }
    { Bytes&b=B["LAND"]; gx=b.get<float>(); gz=b.get<float>(); gs=b.get<float>(); gnx=int(b.get<uint32_t>()); gnz=int(b.get<uint32_t>()); land=undelta(b,gnx,gnz); kind=std::move(B["KIND"].b); }
    { Bytes&b=B["WIDE"]; fs=b.get<float>(); fn=int(b.get<uint32_t>()); wide=undelta(b,fn,fn); }
    { Bytes&b=B["ROAD"]; const uint32_t n=b.get<uint32_t>(); for(uint32_t i=0;i<n;i++){ Tile t; t.x=b.get<float>(); t.z=b.get<float>(); const uint32_t v=b.get<uint32_t>(),p=b.get<uint32_t>(),q=b.get<uint32_t>(); b.read(t.v,v); b.read(t.far,p); b.read(t.near,q); tiles.push_back(std::move(t)); } }
    { Bytes&b=B["KERB"]; const uint32_t n=b.get<uint32_t>(); for(uint32_t i=0;i<n;i++){ std::vector<float2> k(b.get<uint32_t>()); for(auto&p:k){ p.x=b.cm(); p.y=b.cm(); } kerbs.push_back(std::move(k)); } }
    { Bytes&b=B["HOUS"]; const uint32_t n=b.get<uint32_t>(); for(uint32_t i=0;i<n;i++){ House h; h.c.x=b.cm(); h.c.y=b.cm(); h.lo=b.get<int16_t>()*.05f; h.top=b.get<int16_t>()*.05f; h.rise=b.get<uint16_t>()*.01f; h.floors=b.get<uint8_t>(); h.near=b.get<uint8_t>()&1; h.nature=b.get<uint8_t>(); h.use=b.get<uint8_t>(); const int rings=b.get<uint8_t>(); b.get<uint8_t>(); const int nv=b.get<uint16_t>(),nt=b.get<uint16_t>();
        std::vector<uint16_t> r; b.read(r,rings); size_t N=0; for(auto k:r) N+=k; std::vector<int16_t> p,low,v; std::vector<uint8_t> fl; b.read(p,N*2); b.read(low,N); b.read(fl,N); b.read(v,size_t(nv)*3); b.read(h.tri,nt); if(p.size()!=N*2||v.size()!=size_t(nv)*3) return false;
        h.side0=int(sides.size()); h.sides=int(N); size_t o=0; auto P=[&](size_t k){ return h.c+simd_make_float2(p[k*2]*.01f,p[k*2+1]*.01f); };
        for(auto k:r){ for(size_t j=0;j<k;j++) sides.push_back({P(o+j),P(o+(j+1)%k),low[o+j]*.05f,uint8_t(fl[o+j]&3),(fl[o+j]&4)!=0}); o+=k; }
        for(int j=0;j<nv;j++){ h.roof.push_back(h.c+simd_make_float2(v[j*3]*.01f,v[j*3+1]*.01f)); h.up.push_back(uint8_t(v[j*3+2])); } houses.push_back(std::move(h)); } }
    { Bytes&b=B["TREE"]; while(b.left()>=12){ Tree t; t.x=b.cm(); t.z=b.cm(); t.kind=b.get<int32_t>(); trees.push_back(t); } }
    for(auto k:{std::pair<const char*,std::vector<float2>*>{"LOOP",&lap},{"AREA",&area}}){ Bytes&b=B[k.first]; while(b.left()>=8){ const float x=b.cm(),y=b.cm(); k.second->push_back(simd_make_float2(x,y)); } }
    std::vector<std::vector<float2>> rings{area}; if(B.count("ISLE")){ Bytes&b=B["ISLE"]; while(b.left()>=4){ std::vector<float2> r(b.get<uint32_t>()); for(auto&p:r){ p.x=b.cm(); p.y=b.cm(); } if(r.size()>2) rings.push_back(std::move(r)); } }
    for(size_t q=0;q<rings.size();q++){ auto&r=rings[q]; double turn=0; for(size_t i=0,j=r.size()-1;i<r.size();j=i++) turn+=double(r[j].x)*r[i].y-double(r[i].x)*r[j].y; if((turn>0)!=(q==0)) std::reverse(r.begin(),r.end()); for(size_t i=0,j=r.size()-1;i<r.size();j=i++) if(simd_distance(r[j],r[i])>1e-3f) brim.push_back({r[j],r[i]}); }
    if(nodes.empty()||edges.empty()||land.size()!=kind.size()||lap.size()<100||area.size()<3) return false;
    for(auto&e:edges) if(e.pts.size()<2||size_t(e.a)>=nodes.size()||size_t(e.b)>=nodes.size()||size_t(e.name)>=names.size()) return false;
    const float X1=gx+(gnx-1)*gs, Z1=gz+(gnz-1)*gs; auto pad=[](float2 a,float2 b,float r,float2&lo,float2&hi){ lo=simd_min(a,b)-r; hi=simd_max(a,b)+r; }; float2 lo,hi;
    kerbAt.open(gx,gz,X1,Z1,8); for(auto&k:kerbs) for(size_t i=1;i<k.size();i++){ pad(k[i-1],k[i],8,lo,hi); kerbAt.add(lo,hi,uint32_t(kerbSeg.size())); kerbSeg.push_back({k[i-1],k[i],0}); } kerbAt.close();
    roadAt.open(gx,gz,X1,Z1,24); for(size_t e=0;e<edges.size();e++) for(size_t i=1;i<edges[e].pts.size();i++){ pad(edges[e].pts[i-1],edges[e].pts[i],40,lo,hi); roadAt.add(lo,hi,uint32_t(roadSeg.size())); roadSeg.push_back({edges[e].pts[i-1],edges[e].pts[i],uint32_t(e)}); } roadAt.close();
    walkAt.open(gx,gz,X1,Z1,16); for(size_t i=0;i<roadSeg.size();i++) if(edges[roadSeg[i].edge].pedestrian){ pad(roadSeg[i].a,roadSeg[i].b,edges[roadSeg[i].edge].half+1,lo,hi); walkAt.add(lo,hi,uint32_t(i)); } walkAt.close();
    farAt.open(gx,gz,X1,Z1,64); for(size_t i=0;i<roadSeg.size();i++){ pad(roadSeg[i].a,roadSeg[i].b,0,lo,hi); farAt.add(lo,hi,uint32_t(i)); } farAt.close();
    sideAt.open(gx,gz,X1,Z1,8); for(auto&h:houses) if(h.near) for(int i=0;i<h.sides;i++){ auto&s=sides[size_t(h.side0+i)]; pad(s.a,s.b,4,lo,hi); sideAt.add(lo,hi,uint32_t(h.side0+i)); } sideAt.close();
    faceAt.open(gx,gz,X1,Z1,8); for(const auto&t:tiles) for(size_t i=0;i+2<t.far.size();i+=3){ Face f; bool road=true; for(int j=0;j<3;j++){ const auto&v=t.v[t.far[i+size_t(j)]]; road&=v.kind==ROAD||v.kind==JUNCTION; f.p[j]=simd_make_float2(t.x+v.x*.01f,t.z+v.z*.01f); } if(!road||fabsf((f.p[1].x-f.p[0].x)*(f.p[2].y-f.p[0].y)-(f.p[1].y-f.p[0].y)*(f.p[2].x-f.p[0].x))<1e-4f) continue; faceAt.add(simd_min(f.p[0],simd_min(f.p[1],f.p[2])),simd_max(f.p[0],simd_max(f.p[1],f.p[2])),uint32_t(face.size())); face.push_back(f); } faceAt.close();
    brimAt.open(gx,gz,X1,Z1,16); for(size_t i=0;i<brim.size();i++){ pad(brim[i].first,brim[i].second,16,lo,hi); brimAt.add(lo,hi,uint32_t(i)); } brimAt.close();
    brimIn.assign(size_t(brimAt.nx)*brimAt.nz,0); for(int j=0;j<brimAt.nz;j++){ const float z=brimAt.z0+(j+.5f)*brimAt.cell; std::vector<float> cut; for(const auto&s:brim) if((s.first.y>z)!=(s.second.y>z)) cut.push_back((s.second.x-s.first.x)*(z-s.first.y)/(s.second.y-s.first.y)+s.first.x); std::sort(cut.begin(),cut.end()); size_t k=0; for(int i=0;i<brimAt.nx;i++){ const float x=brimAt.x0+(i+.5f)*brimAt.cell; while(k<cut.size()&&cut[k]<x) k++; brimIn[size_t(j)*brimAt.nx+i]=k&1; } }
    auto near=[](const float (*line)[2],int count,bool closed,float x,float z,float within){ for(int i=0;i+(closed?0:1)<count;i++){ const float* a=line[i]; const float* b=line[(i+1)%count]; const float ex=b[0]-a[0],ez=b[1]-a[1],u=std::clamp(((x-a[0])*ex+(z-a[1])*ez)/(ex*ex+ez*ez),0.f,1.f); if(hypotf(x-a[0]-ex*u,z-a[1]-ez*u)<within) return true; } return false; };
    trees.erase(std::remove_if(trees.begin(),trees.end(),[](const Tree&t){ const float x=t.x,z=t.z; return hypotf((x-749)/30,(z-2330.5f)/36)<1||(x>1008&&x<1032&&z>2324&&z<2362)||(x>1038&&x<1120&&z>2212&&z<2284)||hypotf(x-2768,z-2853)<15||hypotf(x-2752,z-2839)<9; }),trees.end());          // nor in the arena of Cimiez, before the monastery, in its garden and the view from it, or round the small dome of the Observatory
    trees.erase(std::remove_if(trees.begin(),trees.end(),[&](const Tree&t){ const float a=t.x-1221,b=t.z+593,u=.8f*a+.6f*b,v=.6f*a-.8f*b; return !clear(t.x,t.z,t.kind==2?.55f:.35f)||near(NICE_AVENUE,11,false,t.x,t.z,9.5f)||near(NICE_PARVIS,4,true,t.x,t.z,7.f)||(t.x>806&&t.x<851&&t.z>-221&&t.z<-188)||(fabsf(u)<16&&v>-6&&v<42)||hypotf(t.x-371.5f,t.z+278)<10; const float ex=t.x+666.4f,ez=t.z+517.5f,k=std::clamp((ex*.96f+ez*.28f)/60.f,0.f,1.f); return hypotf(ex-57.6f*k,ez-16.8f*k)<17; }),trees.end());          // none grows out of the carriageway, in front of the war memorial, in the fountain or across the front of the Negresco
    trunkAt.open(gx,gz,X1,Z1,16); for(size_t i=0;i<trees.size();i++){ float2 p=simd_make_float2(trees[i].x,trees[i].z); trunkAt.add(p-1,p+1,uint32_t(i)); } trunkAt.close();
    std::vector<float2> edge; for(float x=-2096;x<=1000;x+=4){ const float k=promKerb(x); float z=k; while(z>k-34&&ground(x,z)==PAVED&&height(x,z)>1.2f) z-=.25f; edge.push_back(simd_make_float2(x,k-z>6&&k-z<33?z+.9f:1e9f)); }          // where the paving ends
    std::vector<float2> line=edge; for(int i=0;i<int(edge.size());i++){ float s=0; int n=0; for(int j=std::max(0,i-4);j<=std::min(int(edge.size())-1,i+4);j++) if(edge[size_t(j)].y<1e8f){ s+=edge[size_t(j)].y-promKerb(edge[size_t(j)].x); n++; } line[size_t(i)].y=n>6?promKerb(edge[size_t(i)].x)+s/n:1e9f; }
    for(size_t i=1;i<line.size();i++) if(i%55>1&&line[i].y<1e8f&&line[i-1].y<1e8f) rails.push_back({line[i-1],line[i]});                     // a way down to the beach every 220 m
    railAt.open(gx,gz,X1,Z1,16); for(size_t i=0;i<rails.size();i++){ const float2 a=rails[i].first,b=rails[i].second; railAt.add(simd_min(a,b)-1,simd_max(a,b)+1,uint32_t(i)); } railAt.close();
    return true;
}

float NiceMap::height(float x,float z) const {
    auto far=[&]{ const float u=std::clamp((x+4096)/fs,0.f,fn-1.001f),v=std::clamp((z+4096)/fs,0.f,fn-1.001f); const int i=int(u),j=int(v); const float*q=&wide[size_t(j)*fn+i]; return lerpf(lerpf(q[0],q[1],u-i),lerpf(q[fn],q[fn+1],u-i),v-j); };
    const float u=(x-gx)/gs, v=(z-gz)/gs, m=std::min({u,v,gnx-1-u,gnz-1-v}); if(m<2) return far();
    const int i=int(u+.5f),j=int(v+.5f); const float a=u-i,b=v-j;      // quadratic B-spline: no creases for a wheel to hit
    const float wa[3]={.5f*(.5f-a)*(.5f-a),.75f-a*a,.5f*(.5f+a)*(.5f+a)}, wb[3]={.5f*(.5f-b)*(.5f-b),.75f-b*b,.5f*(.5f+b)*(.5f+b)};
    float s=0; for(int q=0;q<3;q++){ const float*r=&land[size_t(j+q-1)*gnx+i-1]; s+=wb[q]*(wa[0]*r[0]+wa[1]*r[1]+wa[2]*r[2]); }
    return m<22?lerpf(far(),s,sstep(2,22,m)):s;
}
int NiceMap::ground(float x,float z) const { const int i=int((x-gx)/gs+.5f),j=int((z-gz)/gs+.5f); return i<0||j<0||i>=gnx||j>=gnz?(wide.empty()?PAVED:GREEN):kind[size_t(j)*gnx+i]; }
// the nearest piece of an outline that has its outside on the right: how far outside we are, and which way is out
template<class S,class G> static float outline(float2 p,const S*seg,const uint32_t*a,const uint32_t*e,G get,float2&out,uint32_t*which=nullptr){
    float best=1e18f,side=0; out=simd_make_float2(0,0); float2 perp=out;
    for(;a!=e;a++){ float2 A,B; get(seg[*a],A,B); const float2 d=B-A; const float l2=std::max(simd_dot(d,d),1e-9f),u=std::clamp(simd_dot(p-A,d)/l2,0.f,1.f); const float2 q=p-(A+d*u); const float r=simd_dot(q,q), sd=(q.x*d.y-q.y*d.x)/sqrtf(l2);
        const float tie=1e-7f+1e-4f*std::min(r,best);                   // at a sharp corner both pieces are equally near, but for the rounding: the one seen most from the front says which side it is
        if(r<best-tie||(r<best+tie&&fabsf(sd)>fabsf(side))){ best=r; side=sd; if(which) *which=*a; perp=simd_make_float2(d.y,-d.x)/sqrtf(l2); out=q; } }
    if(best>1e17f) return 1e9f; const float r=sqrtf(best); out=side<0?perp:r>1e-4f?out/r:perp; return side<0?-r:r;
}
float NiceMap::tarmac(float x,float z) const {
    const int c=kerbAt.cellOf(x,z); if(c<0) return 50; const uint32_t a=kerbAt.start[c],b=kerbAt.start[c+1]; float2 n;
    if(a<b){ const float d=outline(simd_make_float2(x,z),kerbSeg.data(),&kerbAt.item[a],&kerbAt.item[0]+b,[](const Seg&s,float2&A,float2&B){ A=s.a; B=s.b; },n); if(fabsf(d)<7.9f) return d; }
    return carriageway(x,z)?-8:50;                                      // far from any kerb: the middle of a wide junction, or no street at all
}
bool NiceMap::carriageway(float x,float z) const {
    const int c=faceAt.cellOf(x,z); if(c<0) return false; const float2 p=simd_make_float2(x,z);
    for(uint32_t i=faceAt.start[c];i<faceAt.start[c+1];i++){ const Face&f=face[faceAt.item[i]]; int pos=0,neg=0; for(int j=0;j<3;j++){ const float2 e=f.p[(j+1)%3]-f.p[j],v=p-f.p[j]; const float s=e.x*v.y-e.y*v.x; pos+=s>=0; neg+=s<=0; } if(pos==3||neg==3) return true; } return false;
}
bool NiceMap::clear(float x,float z,float r) const {
    if(tarmac(x,z)<r||carriageway(x,z)) return false; for(int k=0;k<8;k++){ const float a=k*.7853982f; if(carriageway(x+cosf(a)*r,z+sinf(a)*r)) return false; } return true;
}
float NiceMap::walkway(float x,float z) const {
    const int c=walkAt.cellOf(x,z); if(c<0) return 50; float best=50; const float2 p=simd_make_float2(x,z);
    for(uint32_t i=walkAt.start[c];i<walkAt.start[c+1];i++){ const Seg&s=roadSeg[walkAt.item[i]]; const float2 d=s.b-s.a; const float u=std::clamp(simd_dot(p-s.a,d)/std::max(simd_dot(d,d),1e-9f),0.f,1.f); best=std::min(best,simd_distance(p,s.a+d*u)-edges[s.edge].half); }
    return best;
}
float NiceMap::street(float x,float z,int*edge,float2*closest,bool riding) const {
    const float2 p=simd_make_float2(x,z); float best=1e18f; int at=0; float2 cl=p;
    auto look=[&](const Seg&s){ if(riding&&edges[s.edge].pedestrian) return; const float2 d=s.b-s.a; const float u=std::clamp(simd_dot(p-s.a,d)/std::max(simd_dot(d,d),1e-9f),0.f,1.f); const float2 q=s.a+d*u; const float r=simd_distance_squared(p,q); if(r<best){ best=r; at=int(s.edge); cl=q; } };
    const int c=roadAt.cellOf(x,z); if(c>=0) for(uint32_t i=roadAt.start[c];i<roadAt.start[c+1];i++) look(roadSeg[roadAt.item[i]]);
    if(best>1600){                                                      // far from everything: rings of large squares, until nothing nearer can follow
        best=1e18f; const Grid&g=farAt; const int i0=std::clamp(int(floorf((x-g.x0)/g.cell)),0,g.nx-1),j0=std::clamp(int(floorf((z-g.z0)/g.cell)),0,g.nz-1);
        for(int r=0;r<std::max(g.nx,g.nz)&&!(r>0&&best<=(r-1)*(r-1)*g.cell*g.cell);r++) for(int j=std::max(0,j0-r);j<=std::min(g.nz-1,j0+r);j++) for(int i=std::max(0,i0-r);i<=std::min(g.nx-1,i0+r);i+=(abs(j-j0)==r||i==i0+r||r==0)?1:std::max(1,i0+r-i)){ if(abs(i-i0)!=r&&abs(j-j0)!=r) continue; const int k=j*g.nx+i; for(uint32_t q=g.start[size_t(k)];q<g.start[size_t(k)+1];q++) look(roadSeg[g.item[q]]); }
    }
    if(edge) *edge=at; if(closest) *closest=cl; return sqrtf(best);
}
float NiceMap::outside(float x,float z,float2&out) const {
    const int c=brimAt.cellOf(x,z); out=simd_make_float2(0,0); if(c<0) return 1e9f; const uint32_t a=brimAt.start[c],b=brimAt.start[c+1];
    if(a<b){ const float d=outline(simd_make_float2(x,z),brim.data(),&brimAt.item[a],&brimAt.item[0]+b,[](const std::pair<float2,float2>&s,float2&A,float2&B){ A=s.first; B=s.second; },out); if(fabsf(d)<15.9f) return d; }
    return brimIn[size_t(c)]?-16.f:1e9f;
}
bool NiceMap::inside(float x,float z) const { float2 n; return outside(x,z,n)<=0; }
bool NiceMap::onCoast(float x,float z) const { return x<5300&&(z>1562||x>(z<555?2175+.132f*(z+500):2303-.121f*(z-555))); }
// metres outside the nearest wall, negative in a house; only walls within 4 m are sure to be in the square, so anything further is "no wall here"
float NiceMap::wallAt(float x,float z,float2&n) const {
    const int c=sideAt.cellOf(x,z); if(c<0||sideAt.start[c]==sideAt.start[c+1]) return 1e9f; uint32_t near=0; const float s=outline(simd_make_float2(x,z),sides.data(),&sideAt.item[sideAt.start[c]],&sideAt.item[0]+sideAt.start[c+1],[](const Side&q,float2&A,float2&B){ A=q.a; B=q.b; },n,&near);
    if(fabsf(s)>=3.95f) return 1e9f; if(s>=0) return s;
    const auto h=std::upper_bound(houses.begin(),houses.end(),int(near),[](int i,const House&q){ return i<q.side0; })-1;             // where houses meet, the end of a shared wall can claim a point in the street
    bool in=false; for(int i=0;i<h->sides;i++){ const Side&q=sides[size_t(h->side0+i)]; if((q.a.y>z)!=(q.b.y>z)&&x<(q.b.x-q.a.x)*(z-q.a.y)/(q.b.y-q.a.y)+q.a.x) in=!in; }
    if(in) return s; n=-n; return -s;
}
bool NiceMap::inHouse(float x,float z) const { float2 n; for(int i=0;i<400;i++,x+=3.5f){ const float s=wallAt(x,z,n); if(s<1e8f) return s<0; if(sideAt.cellOf(x,z)<0) break; } return false; }      // no wall within a step means none was crossed
bool NiceMap::collide(float&x,float&z,float r,float2&n,float&pen,int*matter) const {
    bool hit=false; int now=MATTER_STONE; auto push=[&](float2 d,float by){ x+=d.x*by; z+=d.y*by; if(!hit||by>pen){ n=d; pen=by; if(matter) *matter=now; } hit=true; };
    for(int pass=0;pass<3;pass++){
        bool moved=false; float2 d;
        const float s=wallAt(x,z,d); now=MATTER_STONE; if(s<r){ push(d,r-s); moved=true; }
        now=MATTER_WOOD; const int c=trunkAt.cellOf(x,z); if(c>=0) for(uint32_t i=trunkAt.start[c];i<trunkAt.start[c+1];i++){ const Tree&t=trees[trunkAt.item[i]]; const float a=x-t.x,b=z-t.z,l=hypotf(a,b),R=r+.24f; if(l<R){ push(l>1e-3f?simd_make_float2(a/l,b/l):simd_make_float2(1,0),R-l); moved=true; } }
        now=MATTER_METAL; const int q=railAt.cellOf(x,z); if(q>=0) for(uint32_t i=railAt.start[q];i<railAt.start[q+1];i++){ const auto&s=rails[railAt.item[i]]; const float2 a=s.first,e=s.second-a,p=simd_make_float2(x,z); const float u=std::clamp(simd_dot(p-a,e)/simd_dot(e,e),0.f,1.f); const float2 o=p-a-e*u; const float l=simd_length(o),R=r+.08f; if(l<R){ push(l>1e-3f?o/l:simd_make_float2(0,1),R-l); moved=true; } }
        for(const auto&t:NICE_TRAMS){ const float2 a=simd_make_float2(t[0],t[1]),e=simd_make_float2(t[2],t[3])-a,p=simd_make_float2(x,z); const float u=std::clamp(simd_dot(p-a,e)/simd_dot(e,e),0.f,1.f); const float2 o=p-a-e*u; const float l=simd_length(o),R=r+1.25f; if(l<R){ push(l>1e-3f?o/l:simd_make_float2(1,0),R-l); moved=true; } }
        for(const auto&c:niceFastPosts()){ now=c.kind==1?MATTER_WOOD:MATTER_METAL; const float a=x-c.x,b=z-c.z,R=r+c.r; if(fabsf(a)>=R||fabsf(b)>=R) continue; const float l=hypotf(a,b); if(l<R){ push(l>1e-3f?simd_make_float2(a/l,b/l):simd_make_float2(1,0),R-l); moved=true; } }
        now=MATTER_METAL; for(const auto&t:NICE_GATE){ const float2 a=simd_make_float2(t[0],t[1]),e=simd_make_float2(t[2],t[3])-a,p=simd_make_float2(x,z); const float u=std::clamp(simd_dot(p-a,e)/simd_dot(e,e),0.f,1.f); const float2 o=p-a-e*u; const float l=simd_length(o),R=r+.4f; if(l<R){ push(l>1e-3f?o/l:simd_make_float2(1,0),R-l); moved=true; } }
        // the Coulee verte: the wooden whale, turtle and dolphins, the feet of the steel arc; and the letters on the quay (see nicepaillon.h)
        for(const auto&c:{simd_make_float3(755,-70,2.3f),simd_make_float3(806,-29,.5f),simd_make_float3(815,-35,.5f),simd_make_float3(277.6f,-278.6f,1.1f),simd_make_float3(322.4f,-261.4f,1.1f)}){ now=c.x>500?MATTER_WOOD:MATTER_METAL; const float a=x-c.x,b=z-c.y,l=hypotf(a,b),R=r+c.z; if(l<R){ push(l>1e-3f?simd_make_float2(a/l,b/l):simd_make_float2(1,0),R-l); moved=true; } }
        for(const auto&w:{simd_make_float4(771,-57.5f,797,-43),simd_make_float4(1051.7f,-579.2f,1049.7f,-558.8f),simd_make_float4(1046.8f,-588,1045.8f,-548)}){ now=w.x<900?MATTER_WOOD:MATTER_STONE; /* the third: behind the letters, where the ground falls away under the paving */ const float2 a=simd_make_float2(w.x,w.y),e=simd_make_float2(w.z,w.w)-a,p=simd_make_float2(x,z); const float u=std::clamp(simd_dot(p-a,e)/simd_dot(e,e),0.f,1.f); const float2 o=p-a-e*u; const float l=simd_length(o),R=r+(w.x<900?3.1f:.5f); if(l<R){ push(l>1e-3f?o/l:simd_make_float2(.7f,.7f),R-l); moved=true; } }
        // the market stalls of the Cours Saleya (centre::market), the light towers of the stunt show and the statue of Place Garibaldi
        now=MATTER_WOOD; { static const float S[][2]={{668,-366.9f},{700,-371.4f},{740,-377.5f},{790,-385.3f},{824,-389.f}}; const simd_float2 p=simd_make_float2(x,z);
            if(x>664&&x<828) for(int i=0;i<4;i++){ const float2 a=simd_make_float2(S[i][0],S[i][1]),e=simd_make_float2(S[i+1][0],S[i+1][1])-a; const float u=std::clamp(simd_dot(p-a,e)/simd_dot(e,e),0.f,1.f); const float2 o=p-a-e*u; const float l=simd_length(o),R=r+2.2f; if(l<R){ push(l>1e-3f?o/l:simd_make_float2(0,1),R-l); moved=true; break; } }
            for(const auto&c:{simd_make_float3(327.7f,-122.7f,.7f),simd_make_float3(344.1f,-159.2f,.7f),simd_make_float3(363.8f,-202.9f,.7f),simd_make_float3(284.9f,-141.9f,.7f),simd_make_float3(301.3f,-178.4f,.7f),simd_make_float3(321.f,-222.1f,.7f),simd_make_float3(1135.f,196.f,4.4f)}){ now=c.z>1?MATTER_STONE:MATTER_METAL; const float a=x-c.x,b=z-c.y,l=hypotf(a,b),R=r+c.z; if(l<R){ push(l>1e-3f?simd_make_float2(a/l,b/l):simd_make_float2(1,0),R-l); moved=true; } } }
        now=MATTER_STONE;
        // the landmarks that stand on open ground: the Fountain of the Sun on Place Masséna and the war memorial of Rauba-Capeu
        { const float a=x-371.5f,b=z+278.f,l=hypotf(a,b),R=r+8.3f; if(l<R){ push(l>1e-3f?simd_make_float2(a/l,b/l):simd_make_float2(1,0),R-l); moved=true; } }
        { const float2 a=simd_make_float2(1210.6f,-600.8f),e=simd_make_float2(20.8f,15.6f),p=simd_make_float2(x,z); const float u=std::clamp(simd_dot(p-a,e)/simd_dot(e,e),0.f,1.f); const float2 o=p-a-e*u; const float l=simd_length(o),R=r+.4f; if(l<R){ push(l>1e-3f?o/l:simd_make_float2(.6f,-.8f),R-l); moved=true; } }
        now=MATTER_WOOD; { const float a=x-832.2f,b=z+205.5f; if(fabsf(a)<6.5f+r+1&&fabsf(b)<8.9f+r+1){ const float ox=fabsf(a)-6.5f,oz=fabsf(b)-8.9f,R=r+.1f;          // the cafe terraces of Place Rossetti (square:: in nicerossetti.h)
            if(ox<R&&oz<R){ if(ox>oz) push(simd_make_float2(a<0?-1.f:1.f,0),R-ox); else push(simd_make_float2(0,b<0?-1.f:1.f),R-oz); moved=true; } } }
        if(!moved) break;
    }
    now=MATTER_STONE;
    { float2 d; const bool coast=onCoast(x,z); const float R=coast?r:0.f,s=outside(x,z,d);          // a parapet along the coast road: one rides up to it, not through it
        if(s>1e8f){ float best=1e18f; float2 q=simd_make_float2(0,0),p=simd_make_float2(x,z); for(const auto&w:brim){ const float2 a=w.first,e=w.second-a; const float u=std::clamp(simd_dot(p-a,e)/std::max(simd_dot(e,e),1e-9f),0.f,1.f); const float2 c=a+e*u; const float l=simd_distance_squared(p,c); if(l<best){ best=l; q=c; } } const float l=sqrtf(best); if(l>1e-4f) push((q-p)/l,l+R+.02f); }
        else if(s>-R) push(-d,s+R+.02f); }
    for(int k=0;k<6;k++){ const float h=height(x,z); if(h>-.02f) break; float2 g=simd_make_float2(height(x+2,z)-height(x-2,z),height(x,z+2)-height(x,z-2)); const float l=simd_length(g); if(l<1e-4f) break; push(g/l,std::clamp(-h/(l*.25f),.05f,1.5f)); }
    return hit;
}
static std::string niceFolder="assets";
void setNiceFolder(const std::string& assets){ niceFolder=assets; }
const NiceMap* niceMap(){ static const NiceMap*m=[]()->const NiceMap*{ auto*n=new NiceMap; for(std::string f:{niceFolder,std::string("assets"),std::string("../../assets"),std::string("../assets")}) if(n->load(f+"/nice/nice.map")) return n; else { delete n; n=new NiceMap; } delete n; fprintf(stderr,"assets/nice/nice.map is missing or damaged\n"); return nullptr; }(); return m; }
#endif
