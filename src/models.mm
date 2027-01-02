#include "models.h"
#include "dash_shape.h"
#include "props.h"
#include "../third_party/meshoptimizer.h"
Geo simplify(const Geo&g,float keep,bool rough){
    if(g.i.empty()) return g; std::vector<uint32_t> rm(g.v.size()); size_t n=meshopt_generateVertexRemap(rm.data(),g.i.data(),g.i.size(),g.v.data(),g.v.size(),sizeof(Vtx)); Geo o; o.v.resize(n); o.i.resize(g.i.size()); meshopt_remapVertexBuffer(o.v.data(),g.v.data(),g.v.size(),sizeof(Vtx),rm.data()); meshopt_remapIndexBuffer(o.i.data(),g.i.data(),g.i.size(),rm.data());
    size_t want=size_t(g.i.size()*keep)/3*3; std::vector<uint32_t> r(o.i.size()); size_t c=rough?meshopt_simplifySloppy(r.data(),o.i.data(),o.i.size(),&o.v[0].p.x,n,sizeof(Vtx),want,1.f,nullptr):meshopt_simplify(r.data(),o.i.data(),o.i.size(),&o.v[0].p.x,n,sizeof(Vtx),want,.05f,0,nullptr); r.resize(c);
    meshopt_optimizeVertexCache(r.data(),r.data(),c,n); std::vector<Vtx> v(n); v.resize(meshopt_optimizeVertexFetch(v.data(),r.data(),c,o.v.data(),n,sizeof(Vtx))); o.v=v; o.i=r; return o;
}
// the same, but with a promise: no point moves further than err metres. bold = seams between colours and hard edges may be crossed as well
Geo slim(const Geo&g,float err,bool bold){
    if(g.i.empty()) return g; std::vector<uint32_t> rm(g.v.size()); size_t n=meshopt_generateVertexRemap(rm.data(),g.i.data(),g.i.size(),g.v.data(),g.v.size(),sizeof(Vtx)); Geo o; o.v.resize(n); o.i.resize(g.i.size()); meshopt_remapVertexBuffer(o.v.data(),g.v.data(),g.v.size(),sizeof(Vtx),rm.data()); meshopt_remapIndexBuffer(o.i.data(),g.i.data(),g.i.size(),rm.data());
    std::vector<uint32_t> r(o.i.size()); size_t c=meshopt_simplify(r.data(),o.i.data(),o.i.size(),&o.v[0].p.x,n,sizeof(Vtx),0,err,meshopt_SimplifyErrorAbsolute|(bold?meshopt_SimplifyPermissive|meshopt_SimplifyPrune:0),nullptr); r.resize(c);
    meshopt_optimizeVertexCache(r.data(),r.data(),c,n); std::vector<Vtx> v(n); v.resize(meshopt_optimizeVertexFetch(v.data(),r.data(),c,o.v.data(),n,sizeof(Vtx))); o.v=v; o.i=r; return o;
}
// the street bike is made of many named pieces: sort them into body, steering, front wheel, rear wheel
void streetBike(const std::string&file,Geo*part){
    Model m=loadModel(file); const float S=.00623f;
    for(auto&p:m.parts){ float3 lo=v3(1e9,1e9,1e9),hi=-lo; for(auto&v:p.g.v){ float3 x=v3(v.p.x,v.p.y,v.p.z); lo=simd_min(lo,x); hi=simd_max(hi,x); } float3 c=(lo+hi)/2; auto is=[&](const char*s){ return p.mat.find(s)!=std::string::npos; }; auto nd=[&](const char*s){ return p.node.find(s)!=std::string::npos; }; if(nd("headlight glass")) continue;
        int k=fabsf(c.y-47.955f)<3&&fabsf(c.z+117.69f)<3?2:fabsf(c.y-49.7f)<2.5f&&fabsf(c.z-117.7f)<2.5f?3:c.z<-62-(160-c.y)*.5f+14?1:0; float3 o=k==2?v3(0,47.955f,-117.69f):k==3?v3(0,49.696f,117.7f):v3(0,0,0);
        bool paint=p.mat=="Paint"; for(auto&v:p.g.v){ v.p={(v.p.x-o.x)*S,(v.p.y-o.y)*S,-(v.p.z-o.z)*S}; v.n.z=-v.n.z; if(paint) v.mr={0,90,255,200}; if(is("Tires")){ v.col={34,33,32,255}; v.mr.y=205; } if(is("Glass")){ v.col={60,60,62,255}; v.mr={0,20,255,0}; } if(is("Seat")) v.mr={0,150,0,0}; if(is("Black_Paint")||is("Wheels")) v.mr.z=120; v.mr.y=std::max<uint8_t>(v.mr.y,30);
            if(nd("tail light")) v.col={210,10,8,255}; if(nd("projector")||nd("LED Lenses")){ v.col={235,226,205,255}; v.mr={0,60,46,255}; } if(nd("tail light LED")||nd("tail light glass")) v.mr={0,60,30,255}; }
        append(part[k],p.g); }
}
// a small board with a number for the tail of the bike, 20 cm wide; the digits are drawn with a few strokes
static void numberPlate(Geo&g,const std::string&n){
    typedef std::vector<float2> L; auto P=[](std::initializer_list<float> v){ L o; for(auto i=v.begin();i!=v.end();i+=2) o.push_back(simd_make_float2(*i,*(i+1))); return o; };
    static const std::vector<std::vector<L>> D={ {P({0,.3f,0,1.3f,.3f,1.6f,.7f,1.6f,1,1.3f,1,.3f,.7f,0,.3f,0,0,.3f})}, {P({.15f,1.25f,.58f,1.6f,.58f,0})}, {P({0,1.25f,.3f,1.6f,.7f,1.6f,1,1.3f,1,1.0f,0,0,1,0})}, {P({0,1.6f,1,1.6f,.5f,.95f,.75f,.95f,1,.7f,1,.3f,.7f,0,.3f,0,0,.3f})}, {P({.72f,0,.72f,1.6f,0,.45f,1,.45f})}, {P({1,1.6f,.1f,1.6f,.05f,.9f,.7f,1.0f,1,.72f,1,.3f,.7f,0,.3f,0,0,.25f})}, {P({.85f,1.6f,.25f,1.15f,0,.65f,0,.3f,.3f,0,.7f,0,1,.3f,1,.6f,.7f,.9f,.3f,.9f,0,.6f})}, {P({0,1.6f,1,1.6f,.35f,0})}, {P({.3f,.85f,0,1.1f,0,1.35f,.3f,1.6f,.7f,1.6f,1,1.35f,1,1.1f,.7f,.85f,.3f,.85f}),P({.3f,.85f,0,.6f,0,.3f,.3f,0,.7f,0,1,.3f,1,.6f,.7f,.85f})}, {P({.15f,0,.75f,.45f,1,.95f,1,1.3f,.7f,1.6f,.3f,1.6f,0,1.3f,0,1.0f,.3f,.7f,.7f,.7f,1,1.0f})} };
    softBox(g,v3(0,0,0),v3(.205f,.165f,.012f),.16f,{242,242,238,255},{0,90,200,0},24,8); if(n.empty()) return; const float k=std::min(.066f,.165f/(n.size()*1.42f)), w=.125f, x0=-(n.size()*1.42f-.42f)*k/2, y0=-.8f*k; const float z=-.0075f; auto dot=[&](float2 p){ return v3(x0+p.x*k,y0+p.y*k,z); }; auto tri=[&](float3 a,float3 b,float3 c){ const uint32_t i=uint32_t(g.v.size()); for(float3 p:{a,b,c}){ Vtx v={}; v.p={p.x,p.y,p.z}; v.n={0,0,-1}; v.col={14,14,16,255}; v.mr={0,110,60,0}; v.wt={255,0,0,0}; g.v.push_back(v); } g.i.insert(g.i.end(),{i,i+1,i+2}); };
    for(size_t c=0;c<n.size();c++) if(n[c]>='0'&&n[c]<='9') for(auto&l:D[n[c]-'0']) for(size_t i=0;i<l.size();i++){ const float2 o=simd_make_float2(float(c)*1.42f,0), a=l[i]+o; for(int q=0;q<8;q++){ const float u=q*.7854f, v=u+.7854f; tri(dot(a),dot(a+simd_make_float2(cosf(u),sinf(u))*w),dot(a+simd_make_float2(cosf(v),sinf(v))*w)); } if(i+1<l.size()){ const float2 b=l[i+1]+o, d=simd_normalize(b-a), m=simd_make_float2(-d.y,d.x)*w; tri(dot(a-m),dot(b-m),dot(b+m)); tri(dot(a-m),dot(b+m),dot(a+m)); } } }
void Models::names(id<MTLDevice> dev,id<MTLCommandQueue> q,const std::string&root){ std::vector<std::pair<std::string,std::string>> row; std::vector<Mesh> pl; for(auto&w:riderList()){ row.push_back({w.back,w.number}); Geo g; numberPlate(g,w.number); pl.push_back(upload(dev,g)); } letters=lettering(dev,q,root,row); plate=pl;
    if(bracket.empty()) for(auto&b:bikeList()){ Geo g; const float4 p=b.plate; for(float x:{-.040f,.040f}) tube(g,{v3(x*.7f,p.z,p.w),v3(x,(p.x+p.z)*.5f+.012f,(p.y+p.w)*.5f),v3(x,p.x+.035f,p.y+.012f)},.0065f,.0065f,8,{34,35,38,255},{120,95,60,0}); bracket.push_back(upload(dev,g)); }
    if(mirrors.empty()) for(int i=0;i<BIKES();i++){ Geo g; if(barMirrors(i)){ const float3 grip=bikeList()[i].seat.grip*.01f; const u8x4 black={17,18,20,255}, mirror={190,196,204,255};
            for(float s:{-1.f,1.f}){ const float3 foot=v3(s*(grip.x-.085f),grip.y+.006f,grip.z+.012f), head=v3(s*(grip.x+.050f),grip.y+.150f,grip.z+.014f);          // from beside the switch block up and out past the grip's line
                softBox(g,foot,v3(.026f,.026f,.026f),.6f,black,{200,80,0,0},10,6); tube(g,{foot,foot+v3(s*.004f,.045f,.008f),v3(s*(grip.x-.035f),grip.y+.108f,grip.z+.028f),head+v3(-s*.035f,-.012f,.012f)},.0065f,.0075f,8,black,{210,80,0,0});
                softBox(g,head,v3(.132f,.076f,.044f),.5f,black,{0,92,70,0},16,10); softBox(g,head+v3(0,0,-.021f),v3(.112f,.060f,.006f),.35f,mirror,{255,14,0,0},14,8); } }          // its glass looks back at the rider
        mirrors.push_back(upload(dev,g)); } }
// Display plane and steering hardware in bike space (metres). The upper lip
// slopes away from the pilot. Each bracket starts at the actual fork pivot.
// The housing takes the shape of what is drawn on it (dash_shape.h): a flat case, or one or two round chrome cups.
static void buildCluster(id<MTLDevice> dev,BikeModel& bike,int model){
    struct Mount { float height, forward, rake, width; };
    static const Mount mounts[]={
        {1.085f,.405f,.65f,.326f}, // Backtalk
        {1.000f,.458f,.61f,.314f}, // Icepick
        {1.005f,.327f,.62f,.353f}, // Hearse
        {1.103f,.365f,.70f,.312f}, // Scapegoat
        {1.065f,.377f,.67f,.332f}, // Nineteen
        {1.205f,.318f,.67f,.312f}, // Midnight SM
        {1.247f,.276f,.17f,.322f}, // Azura Glide: in the fairing
    };
    const auto& m=mounts[model<int(std::size(mounts))?model:0];
    const DashShape shape=dashShape(model);
    const bool round=model==2||model==4;
    const float unit=m.width/(round?498.f:462.f);
    const float3 center=v3(0,m.height,m.forward);
    const float3 up=v3(0,cosf(m.rake),sinf(m.rake)), back=v3(0,-up.z,up.y);
    bike.display=simd_matrix(make_float4(v3(unit,0,0),0),make_float4(-up*unit,0),
                             make_float4(back,0),make_float4(center,1));
    Geo g;
    const u8x4 rubber={28,31,37,255}, metal={110,118,124,255}, alloy={196,78,40,0}, chrome={190,196,204,255};
    const float height=shape.h*unit, width=shape.w*unit;
    auto lay=[&](size_t from){ for(size_t i=from;i<g.v.size();i++){ auto& v=g.v[i];          // from the screen's own flat (x across, y up, z away from the rider) into the bike
        auto tilt=[&](auto p){ return v3(p.x,0,0)+up*p.y+back*p.z; };
        const float3 p=center+tilt(v.p), n=tilt(v.n);
        v.p={p.x,p.y,p.z}; v.n={n.x,n.y,n.z};
    } };
    if(shape.pods){
        for(int pod=0;pod<shape.pods;pod++){ const float x=shape.pods>1?(pod?1.f:-1.f)*shape.dx*unit:0, r=shape.r*unit; const size_t from=g.v.size(), tris=g.i.size();
            auto R=[](float radius,float depth){ return simd_make_float2(radius,depth); };
            lathe(g,v3(0,0,0),{R(r*.985f,.002f),R(r*1.03f,.004f),R(r*1.035f,.014f),R(r*.98f,.030f),R(r*.84f,.048f),R(r*.55f,.060f),R(0,.062f)},40,[&](int){ return chrome; },{235,45,60,0});
            for(size_t i=from;i<g.v.size();i++){ auto&p=g.v[i].p; auto&n=g.v[i].n; p={p.x+x,p.z,p.y}; n={n.x,n.z,n.y}; }          // the cup lies on its side, its mouth towards the rider
            for(size_t i=tris;i+2<g.i.size();i+=3) std::swap(g.i[i+1],g.i[i+2]);
            lay(from); }
    } else {
        softBox(g,v3(0,0,.036f),v3(width+.010f,height+.012f,.056f),model==3?.16f:.30f,rubber,{20,158,0,0});
        softBox(g,v3(0,0,.012f),v3(width+.004f,height+.005f,.018f),model==3?.14f:.28f,
                model==3?metal:rubber,model==3?alloy:u8x4{20,120,0,0});
        lay(0);
    }
    if(model==6){ const size_t from=g.v.size(); softBox(g,v3(0,0,.014f),v3(124*unit,176*unit,.022f),.30f,rubber,{20,130,0,0}); lay(from); bike.cluster=upload(dev,g); return; }          // the fairing carries it all
    const float3 stem=bike.pivot;
    for(float side:{-1.f,1.f}){
        const float3 clamp=stem+v3(.063f*side,.036f,0);
        const float3 lug=center-up*(height*.30f)+back*.045f+v3((shape.pods==1?.060f:.109f)*side,0,0);
        tube(g,{clamp,lug},.013f,.010f,10,metal,alloy);
        tube(g,{clamp,clamp*.68f+lug*.32f},.018f,.018f,12,rubber,{10,148,0,0});
        softBox(g,clamp,v3(.049f,.052f,.055f),.35f,metal,alloy,12,8);
        tube(g,{clamp+v3(0,.026f,0),clamp+v3(0,.033f,0)},.012f,.010f,6,metal,alloy);
    }
    tube(g,{stem-v3(.17f,0,0),stem+v3(-.09f,.036f,0),stem+v3(.09f,.036f,0),stem+v3(.17f,0,0)},
         .015f,.015f,12,rubber,{150,95,24,0});
    bike.cluster=upload(dev,g);
}

static constexpr int CUFF_KIND=21, PLATE_KIND=22;          // as in outfit.mm
void Models::load(id<MTLDevice> dev,id<MTLCommandQueue> q,const std::string&root){
    std::string A=root+"/assets/"; bike=loadBikes(dev,q,root);
    for(int i=0;i<int(bike.size());++i) buildCluster(dev,bike[i],i);
    // the rider: thicken the body into a leather suit
    Model m=loadModel(A+"models/rider.glb"); rig.init(m.skin); Geo g; for(auto&p:m.parts) append(g,p.g);
    for(auto&v:g.v){ float ax=fabsf(v.p.x), puff=v.p.y>150?0:ax>72?.75f:ax>20&&v.p.y>120?1.7f:v.p.y<98?.2f+1.4f*sstep(31,36,v.p.y):2.3f; v.p.x+=v.n.x*puff; v.p.y+=v.n.y*puff; v.p.z+=v.n.z*puff; }
    for(auto&v:g.v) v.mr={0,120,0,0}; outfit(g,rig); names(dev,q,root);
    { Geo l; l.v=g.v; std::vector<bool> on(rig.s.name.size()); for(size_t j=0;j<on.size();j++) for(int q=int(j);q>=0;q=rig.s.parent[q]) if(q==rig.arm[0]||q==rig.arm[1]||q==rig.leg[0]||q==rig.leg[1]){ on[j]=true; break; } auto limb=[&](uint32_t i){ const Vtx&v=g.v[i]; return (on[v.jn.x]?v.wt.x:0)+(on[v.jn.y]?v.wt.y:0)+(on[v.jn.z]?v.wt.z:0)+(on[v.jn.w]?v.wt.w:0)>150; }; for(size_t i=0;i<g.i.size();i+=3) if(limb(g.i[i])&&limb(g.i[i+1])&&limb(g.i[i+2])) l.i.insert(l.i.end(),{g.i[i],g.i[i+1],g.i[i+2]}); limbs=upload(dev,l);
      std::vector<uint32_t> keep; auto ours=[&](uint32_t i){ const Vtx&v=g.v[i]; return v.p.y>120&&((fabsf(v.p.x)>64&&v.mr.w<CUFF_KIND)||v.mr.w==CUFF_KIND||(v.mr.w==PLATE_KIND&&fabsf(v.p.x)>69)); }; for(size_t i=0;i<l.i.size();i+=3) if(!(ours(l.i[i])&&ours(l.i[i+1])&&ours(l.i[i+2]))) keep.insert(keep.end(),{l.i[i],l.i[i+1],l.i[i+2]}); l.i=keep; for(auto&v:l.v) if(v.p.y>120&&v.mr.w<CUFF_KIND){ const float thin=1.2f*sstep(34,46,fabsf(v.p.x)); v.p.x-=v.n.x*thin; v.p.y-=v.n.y*thin; v.p.z-=v.n.z*thin; }          // so close to the eye a padded sleeve hides the hands
      // the open end at the shoulder is never in view; but no point of an arm may stay with the chest, or the sleeve would stretch back to it when the shoulder is held elsewhere
      for(auto&v:l.v) if(v.p.y>100&&fabsf(v.p.x)>12){ const int side=v.p.x>0?0:1; uint8_t*j=&v.jn.x,*wt=&v.wt.x; for(int k=0;k<4;k++){ bool mine=false; for(int q=j[k];q>=0;q=rig.s.parent[q]) mine|=q==rig.arm[side]; if(!mine&&wt[k]) j[k]=uint8_t(rig.arm[side]); } }
      arms=upload(dev,l); sleeve=l; }
    suit[0]=upload(dev,g); suit[1]=upload(dev,simplify(g,.35f)); suit[2]=upload(dev,simplify(g,.08f));
    Model h=loadModel(A+"models/helmet.glb"); Geo k; float3 lo=v3(1e9,1e9,1e9),hi=-lo,gl=v3(0,0,0); int gn=0;
    for(auto&p:h.parts){ bool vis=p.node.find("Glass")!=std::string::npos; for(auto&v:p.g.v){ float3 x=v3(v.p.x,v.p.y,v.p.z); lo=simd_min(lo,x); hi=simd_max(hi,x); if(vis){ gl+=x; gn++; } } append(k,p.g); }
    float3 c=(lo+hi)/2; gl=gl/gn-c; float s=25.2f/(hi.x-lo.x), zf=gl.z<0?-1:1; int hj=rig.head; float3 at=m.skin.bind[hj]+v3(0,8.5f,2.5f);
    for(auto&v:k.v){ v.p={(v.p.x-c.x)*s*zf+at.x,(v.p.y-c.y)*s+at.y,(v.p.z-c.z)*s*zf+at.z}; v.n.x*=zf; v.n.z*=zf; v.mr.z=230; v.jn={uint8_t(hj),0,0,0}; v.wt={255,0,0,0}; }
    id<MTLTexture> hb=modelTex(dev,q,h,h.parts[0].base,true), ha=modelTex(dev,q,h,h.parts[0].arm,false); helmet[0]=upload(dev,simplify(k,.18f)); helmet[1]=upload(dev,simplify(k,.06f,true)); helmet[2]=upload(dev,simplify(k,.01f,true)); for(auto&x:helmet){ x.base=hb; x.arm=ha; }
    printf("rider: %d, %d, %d triangles; helmet %d, %d, %d\n",suit[0].count/3,suit[1].count/3,suit[2].count/3,helmet[0].count/3,helmet[1].count/3,helmet[2].count/3);
}
