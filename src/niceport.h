// Port Lympia: the stone quays round the basin, their bollards and lamps, and the boats moored stern to the quay.
// The outline of the water is IGN's (BD TOPO, "Retenue-bassin portuaire"), simplified to 1.5 m. Included by nicecity.h, inside namespace nicetown.
#pragma once

namespace port {
static const float BASIN[][2]={
    {1849.5f,-786.1f},{1844.2f,-784.5f},{1838.8f,-792.3f},{1840.7f,-798.4f},{1853.5f,-806.8f},{1887.2f,-818.6f},{1895.2f,-824.5f},{1879.3f,-844.5f},{1887.7f,-851.7f},{1806.0f,-947.0f},
    {1798.5f,-935.5f},{1786.2f,-919.9f},{1782.5f,-922.6f},{1688.2f,-819.0f},{1681.0f,-811.3f},{1642.0f,-769.0f},{1644.2f,-765.9f},{1626.0f,-752.8f},{1624.0f,-755.5f},{1541.3f,-697.6f},
    {1547.5f,-688.8f},{1538.2f,-682.5f},{1547.9f,-668.0f},{1531.2f,-661.8f},{1511.6f,-674.7f},{1395.3f,-503.0f},{1393.9f,-495.4f},{1404.6f,-453.4f},{1415.4f,-425.6f},{1425.6f,-418.2f},
    {1479.5f,-407.3f},{1483.2f,-380.3f},{1425.1f,-373.1f},{1431.4f,-326.3f},{1469.2f,-331.7f},{1481.8f,-234.7f},{1447.0f,-231.0f},{1465.7f,-90.2f},{1620.3f,-109.6f},{1586.9f,-371.1f},
    {1561.8f,-381.6f},{1533.2f,-400.0f},{1531.4f,-417.1f},{1570.6f,-479.4f},{1586.7f,-484.1f},{1556.7f,-589.6f},{1565.7f,-594.7f},{1570.1f,-580.2f},{1580.2f,-583.2f},{1579.3f,-586.8f},
    {1591.7f,-590.5f},{1599.1f,-562.9f},{1830.6f,-630.0f},{1789.1f,-769.7f},{1808.1f,-779.2f},{1812.1f,-766.1f},{1821.4f,-765.7f},{1826.5f,-755.7f},{1843.0f,-762.0f},{1846.1f,-757.0f},
    {1842.9f,-747.0f},{1861.3f,-682.0f},{1868.6f,-666.2f},{1877.5f,-663.1f},{1897.0f,-677.8f},{1930.4f,-731.5f},{1914.0f,-751.8f},{1915.8f,-770.8f},{1925.0f,-774.2f},{1903.3f,-809.6f},
    {1851.2f,-797.1f}};
constexpr int N=int(sizeof BASIN/sizeof BASIN[0]);
static float2 P(int i){ return simd_make_float2(BASIN[i%N][0],BASIN[i%N][1]); }
static bool inside(float2 p){ bool in=false; for(int i=0;i<N;i++){ const float2 a=P(i),b=P(i+1); if((a.y>p.y)!=(b.y>p.y)&&p.x<a.x+(p.y-a.y)/(b.y-a.y)*(b.x-a.x)) in=!in; } return in; }
static float away(float2 p){                                   // metres from the water's edge
    float d=1e9f; for(int i=0;i<N;i++){ const float2 a=P(i),e=P(i+1)-a; const float k=std::clamp(simd_dot(p-a,e)/std::max(1e-4f,simd_dot(e,e)),0.f,1.f); d=std::min(d,simd_distance(p,a+e*k)); } return d;
}

// a four-cornered face which is seen from the side `look` points to
static void face(Geo&g,float3 a,float3 b,float3 c,float3 d,float3 look,u8x4 col,u8x4 mr){ if(dot(cross(b-a,c-a),look)<0) quad(g,b,a,d,c,col,mr); else quad(g,a,b,c,d,col,mr); }

// ---------------------------------------------------------------- boats: o = middle of the stern on the water, f = towards the bow
// g is seen from anywhere; d holds the small things, drawn only from nearby
struct Boat { float L,B,F,sheer; bool sharp; u8x4 hull,stripe,deck; };
static void hull(Geo&g,Geo&d,float3 o,float3 f,const Boat&b){
    const float3 r=v3(-f.z,0,f.x),up=v3(0,1,0); const u8x4 paint={40,70,110,0},wood={0,190,0,0};
    constexpr int S=10;
    auto half=[&](float s){ if(b.sharp) return b.B*.5f*sqrtf(std::max(0.f,sinf(3.14159265f*(.03f+.97f*s))));
        return b.B*.5f*(s<.55f?.86f+.14f*sinf(s/.55f*1.5707963f):powf(std::max(0.f,cosf((s-.55f)/.45f*1.5707963f)),.7f)); };
    auto top=[&](float s){ const float q=2*s-1; return b.F+b.sheer*(b.sharp?q*q:std::max(0.f,q)); };
    for(int i=0;i<S;i++){ const float s=i/float(S),t=(i+1)/float(S);
        const float3 c0=o+f*(b.L*s),c1=o+f*(b.L*t);
        for(float k:{-1.f,1.f}){ const float3 out_=r*k;
            const float3 w0=c0+r*(k*half(s)*.74f)-up*.25f,w1=c1+r*(k*half(t)*.74f)-up*.25f,m0=c0+r*(k*half(s))+up*(top(s)*.62f),m1=c1+r*(k*half(t))+up*(top(t)*.62f),
                         d0=c0+r*(k*half(s)*1.02f)+up*top(s),d1=c1+r*(k*half(t)*1.02f)+up*top(t);
            face(g,w0,w1,m0,m1,out_,b.hull,paint); face(g,m0,m1,d0,d1,out_,b.stripe,paint);
            tube(d,{d0+up*.03f,d1+up*.03f},.05f,.05f,4,b.deck,wood); }
        face(g,c0-r*half(s)+up*(top(s)-.08f),c1-r*half(t)+up*(top(t)-.08f),c0+r*half(s)+up*(top(s)-.08f),c1+r*half(t)+up*(top(t)-.08f),up,b.deck,wood); }
    const float h=half(0); face(g,o-r*(h*.74f)-up*.25f,o+r*(h*.74f)-up*.25f,o-r*h+up*top(0),o+r*h+up*top(0),f*-1,b.hull,paint);
}
// the little fishing boat of the Riviera: pointed at both ends, loud colours, a stem post which stands up at the bow
static void pointu(Geo&g,Geo&d,float3 o,float3 f,float L,int seed){
    static const u8x4 HULL[5]={{28,96,176,255},{190,46,38,255},{236,232,220,255},{30,128,96,255},{226,170,40,255}},TRIM[5]={{236,232,220,255},{240,190,50,255},{30,92,170,255},{236,232,220,255},{180,44,40,255}};
    const Boat b={L,L*.36f,.62f,.34f,true,HULL[seed%5],TRIM[(seed/5)%5],{168,122,78,255}}; hull(g,d,o,f,b);
    const float3 bow=o+f*(L*.985f),up=v3(0,1,0); tube(d,{bow+up*.4f,bow+up*1.5f},.07f,.06f,6,b.stripe,{40,70,80,0});
    if(seed%3==0){ tube(d,{o+f*(L*.55f)+up*.5f,o+f*(L*.55f)+up*3.4f},.045f,.03f,5,{150,112,70,255},{0,180,0,0}); }
    else box(g,o+f*(L*.34f)+up*.66f,v3(L*.22f,.34f,L*.18f),yawOf(f),TRIM[(seed/3)%5],{30,90,60,0});
}
static void sailer(Geo&g,Geo&d,float3 o,float3 f,float L,int seed){
    static const u8x4 HULL[4]={{240,240,236,255},{22,42,84,255},{232,234,238,255},{116,22,32,255}};
    const Boat b={L,L*.29f,1.05f,.18f,false,HULL[(seed/3)%4],{206,210,214,255},{196,170,128,255}}; hull(g,d,o,f,b);
    const float3 up=v3(0,1,0),foot=o+f*(L*.52f)+up*1.0f; const float h=L*1.25f; const u8x4 alu={190,194,200,255},sail={232,228,214,255},am={180,70,0,0};
    box(g,o+f*(L*.42f)+up*1.3f,v3(L*.34f,.55f,L*.17f),yawOf(f),{238,238,234,255},{20,80,60,0});
    tube(g,{foot,foot+up*h},.10f,.05f,6,alu,am); tube(d,{foot+up*1.5f,foot+up*1.5f-f*(L*.42f)},.05f,.05f,5,alu,am); tube(d,{foot+up*1.72f,foot+up*1.72f-f*(L*.40f)},.16f,.09f,6,sail,{0,200,0,0});
    tube(d,{foot+up*h,o+f*(L*.98f)+up*1.2f},.012f,.012f,3,alu,am); tube(d,{foot+up*h,o+up*1.15f},.012f,.012f,3,alu,am);
    box(g,foot+up*(h+.08f),v3(.12f,.12f,.12f),0,{255,244,214,255},{0,40,20,255});
}
// one deck of a big boat: straight aft, narrower and raked towards the bow, with its band of dark glass
static void tier(Geo&g,float3 o,float3 f,float u0,float u1,float w,float y,float h,float rake,int lit){
    const float3 r=v3(-f.z,0,f.x),up=v3(0,1,0); const u8x4 white={244,244,240,255},gel={20,70,90,0},glass={58,72,88,255},warm={255,198,130,255},panes={0,40,uint8_t(lit),154};
    auto at=[&](float u,float k,float v){ return o+f*u+r*(k*w*.5f)+up*(y+v); };
    const float m=u1-(u1-u0)*.22f;                                                  // where the sides begin to close
    for(float k:{-1.f,1.f}){ const float3 out_=r*k;
        face(g,at(u0,k,0),at(m,k,0),at(u0,k,h),at(m-rake*.4f,k,h),out_,white,gel);
        face(g,at(m,k,0),at(u1,k*.5f,0),at(m-rake*.4f,k,h),at(u1-rake,k*.46f,h),out_+f*.5f,white,gel);
        face(g,at(u0+.5f,k*1.012f,h*.36f),at(m-rake*.25f,k*1.012f,h*.36f),at(u0+.5f,k*1.012f,h*.76f),at(m-rake*.35f,k*1.012f,h*.76f),out_,lit?warm:glass,lit?panes:u8x4{200,30,0,0});
        face(g,at(m,k*1.012f,h*.36f),at(u1-rake*.36f,k*.512f,h*.36f),at(m-rake*.4f,k*1.012f,h*.78f),at(u1-rake*.8f,k*.48f,h*.78f),out_+f*.5f,glass,{200,30,0,0}); }
    face(g,at(u1,-.5f,0),at(u1,.5f,0),at(u1-rake,-.46f,h),at(u1-rake,.46f,h),f+up,white,gel);
    face(g,at(u1-rake*.36f,-.47f,h*.38f),at(u1-rake*.36f,.47f,h*.38f),at(u1-rake*.82f,-.44f,h*.84f),at(u1-rake*.82f,.44f,h*.84f),f+up*1.01f,glass,{200,30,0,0});
    face(g,at(u0,-1,0),at(u0,1,0),at(u0,-1,h),at(u0,1,h),f*-1,white,gel);
    face(g,at(u0-.5f,-1.06f,h+.06f),at(u0-.5f,1.06f,h+.06f),at(m-rake*.4f,-1.06f,h+.06f),at(m-rake*.4f,1.06f,h+.06f),up,white,gel);          // the roof, which oversails
    face(g,at(m-rake*.4f,-1.06f,h+.06f),at(m-rake*.4f,1.06f,h+.06f),at(u1-rake*.7f,-.5f,h+.06f),at(u1-rake*.7f,.5f,h+.06f),up,white,gel);
    for(float k:{-1.f,1.f}) face(g,at(u0-.5f,k*1.06f,h-.06f),at(m-rake*.4f,k*1.06f,h-.06f),at(u0-.5f,k*1.06f,h+.06f),at(m-rake*.4f,k*1.06f,h+.06f),r*k,white,gel);
}
static void yacht(Geo&g,Geo&d,float3 o,float3 f,float L,int seed){
    static const u8x4 HULL[3]={{246,246,242,255},{20,30,58,255},{238,238,240,255}};
    const Boat b={L,L*.24f,1.1f+L*.065f,L*.035f,false,HULL[(seed%7)%3],{250,250,248,255},{206,178,132,255}}; hull(g,d,o,f,b);
    const float3 up=v3(0,1,0),r=v3(-f.z,0,f.x); const float deck=b.F-.08f,h=1.15f+L*.032f; const u8x4 white={244,244,240,255},gel={20,70,90,0};
    for(float k:{-1.f,1.f}) for(float u=L*.18f;u<L*.62f;u+=1.5f){ const float3 q=o+f*u+r*(k*(b.B*.5f+.012f))+up*(b.F*.46f); face(d,q,q+f*.7f,q+up*.3f,q+f*.7f+up*.3f,r*k,{255,196,120,255},{0,40,uint8_t((int(u)+seed)%3?3:9),154}); }          // portholes
    tier(g,o,f,L*.14f,L*.70f,b.B*.76f,deck,h,h*.9f,seed%3?7:0); if(L>17) tier(g,o,f,L*.20f,L*.55f,b.B*.56f,deck+h+.12f,h*.85f,h,seed%4?0:6);
    const float ry=deck+(L>17?h*1.85f:h)+.24f; const float3 m=o+f*(L*.28f)+up*ry;
    for(float k:{-1.f,1.f}) tube(d,{m+r*(k*b.B*.22f),m-f*.7f+up*1.0f+r*(k*.15f)},.08f,.05f,5,white,gel);
    tube(d,{m-f*.7f+up*1.0f,m-f*.9f+up*2.1f},.04f,.02f,4,white,gel);
    box(g,m-f*.9f+up*2.16f,v3(.14f,.14f,.14f),0,{235,245,255,255},{0,40,26,255});
    for(float k:{-1.f,1.f}){ const float3 a=o+r*(k*b.B*.42f)+up*(deck+.95f),c=o+f*(L*.5f)+r*(k*b.B*.47f)+up*(deck+.95f); tube(d,{a,c,o+f*(L*.96f)+up*(b.F+b.sheer+.85f)},.025f,.025f,4,{196,200,206,255},{200,60,0,0}); }
    box(g,o-f*.35f+up*.22f,v3(.7f,.1f,b.B*.72f),yawOf(f),{206,178,132,255},{0,200,0,0});          // the bathing step at the stern
}
}

// ------------------------------------------------ the whole harbour
static void harbour(const CityGrid& G,CityGeo& O){
    using namespace port; const NiceMap&M=*G.real; const float3 up=v3(0,1,0); const u8x4 stone={188,166,138,255},cope={228,216,194,255},paved={196,182,160,255},iron={38,40,44,255},rope={150,132,100,255};
    const u8x4 rough={0,222,0,0},satin={90,140,0,0};
    struct Moored { float2 a,b; float r; }; std::vector<Moored> taken;
    auto clearFor=[&](float2 a,float2 b,float r){ for(int i=0;i<=6;i++){ const float2 p=a+(b-a)*(i/6.f); if(!inside(p)) return false;
            for(const auto&t:taken){ const float2 e=t.b-t.a; const float k=std::clamp(simd_dot(p-t.a,e)/std::max(1e-4f,simd_dot(e,e)),0.f,1.f); if(simd_distance(p,t.a+e*k)<r+t.r+.35f) return false; } } return true; };
    float since=0,lampAt=8; int boats=0;
    for(int i=0;i<N;i++){
        const float2 a=P(i),e=P(i+1)-a; const float len=simd_length(e); if(len<.5f) continue; const float2 d=e/len; float2 n=simd_make_float2(d.y,-d.x); if(!inside(a+e*.5f+n*.8f)) n=-n;          // n: out over the water
        const float3 n3=v3(n.x,0,n.y),t3=v3(d.x,0,d.y);
        // the quay: a stone face a little way out (the ground slopes under it), its coping and the paving behind
        const int steps=std::max(1,int(len/6.f+.99f));
        auto high=[&](float u){ const float2 q=a+d*u-n*5.f; return std::clamp(M.height(q.x,q.y),1.0f,2.3f); };
        auto back=[&](float u){ for(float k=5.f;k>0;k-=1.f){ const float2 q=a+d*u-n*k; if(M.tarmac(q.x,q.y)>.4f) return k; } return 0.f; };
        auto at=[&](float u,float out_,float y){ const float2 q=a+d*u+n*out_; return v3(q.x,y,q.y); };
        Geo&Q=O.bPlain[size_t(farBlock(a+e*.5f))];
        for(int s=0;s<steps;s++){ const float u=len*s/steps,w=len*(s+1)/steps,h0=high(u),h1=high(w),k0=back(u),k1=back(w);
            face(Q,at(u,1.5f,-1.6f),at(w,1.5f,-1.6f),at(u,1.5f,h0),at(w,1.5f,h1),n3,stone,rough);
            face(Q,at(u,1.52f,-.05f),at(w,1.52f,-.05f),at(u,1.52f,.22f),at(w,1.52f,.22f),n3,{84,86,70,255},satin);          // the wet foot of the wall
            face(Q,at(u,1.72f,h0-.22f),at(w,1.72f,h1-.22f),at(u,1.72f,h0+.14f),at(w,1.72f,h1+.14f),n3,cope,rough);
            face(Q,at(u,1.72f,h0+.14f),at(w,1.72f,h1+.14f),at(u,.9f,h0+.14f),at(w,.9f,h1+.14f),up,cope,rough);
            face(Q,at(u,.9f,h0+.07f),at(w,.9f,h1+.07f),at(u,-k0,h0+.07f),at(w,-k1,h1+.07f),up,paved,rough); }
        face(Q,at(len,-1.f,-1.6f),at(len,1.5f,-1.6f),at(len,-1.f,high(len)),at(len,1.5f,high(len)),t3,stone,rough);
        face(Q,at(0,-1.f,-1.6f),at(0,1.5f,-1.6f),at(0,-1.f,high(0)),at(0,1.5f,high(0)),t3*-1,stone,rough);
        // bollards and lamps
        for(float u=since;u<len;u+=9.f){ const float3 p=at(u,1.15f,high(u)+.14f); lathe(O.bPlain[size_t(nearBlock(simd_make_float2(p.x,p.z)))],p,{simd_make_float2(.17f,0),simd_make_float2(.13f,.34f),simd_make_float2(.22f,.44f),simd_make_float2(.02f,.54f)},8,[&](int){ return iron; },satin); }
        since=fmodf(since+9.f-fmodf(len,9.f),9.f);
        for(;lampAt<len;lampAt+=27.f){ const float2 q=a+d*lampAt-n*1.4f; if(M.tarmac(q.x,q.y)<.8f||M.inHouse(q.x,q.y)) continue; const float3 p=v3(q.x,high(lampAt)+.07f,q.y); Geo&L=O.bPlain[size_t(nearBlock(q))];
            tube(L,{p,p+up*3.6f},.08f,.05f,6,iron,satin); box(L,p+up*3.8f,v3(.36f,.44f,.36f),yawOf(t3),{255,190,104,255},{0,40,30,255}); box(L,p+up*4.08f,v3(.46f,.1f,.46f),yawOf(t3),iron,satin);
            O.lamps.push_back({make_float4(p+up*3.6f+n3*.6f,15),make_float4(v3(1,.62f,.30f)*70,0),make_float4(0,1,0,-1)}); }
        lampAt-=len;
        // boats, stern to the quay: fishing boats at the head of the port, sails on the west quay, yachts where the water is deep
        if(len<12) continue;
        const float2 mid=a+e*.5f; const int kind=mid.y>-255?0:(mid.x<1560&&mid.y>-520)?1:2;
        for(float u=3.5f;u<len-3.f;){
            const int seed=boats*7+int(h01(boats,i)*97); const float r=h01(seed,3);
            const float L=kind==0?5.2f+r*2.2f:kind==1?9.f+r*4.f:15.f+r*r*17.f,B=L*(kind==0?.36f:kind==1?.29f:.24f);
            const float2 stern=a+d*(u+B*.5f)+n*2.7f,bow=stern+n*L;
            if(u+B<len-.5f&&clearFor(stern,bow+n*3.f,B*.5f)){
                Geo&H=O.bPlain[size_t(farBlock(stern))],&D=O.bPlain[size_t(nearBlock(stern))]; const float3 o=v3(stern.x,0,stern.y);
                if(kind==0) pointu(H,D,o,n3,L,seed); else if(kind==1) sailer(H,D,o,n3,L,seed); else yacht(H,D,o,n3,L,seed);
                for(float k:{-1.f,1.f}) tube(O.bPlain[size_t(nearBlock(stern))],{o+t3*(k*B*.3f)+up*(kind==0?.6f:1.f),at(u+B*.5f+k*B*.6f,1.1f,high(u)+.45f)},.025f,.025f,3,rope,rough);
                taken.push_back({stern,bow,B*.5f}); boats++; u+=B+(kind==0?.7f:1.2f);
            } else u+=2.f;
        }
    }
    printf("nice: %d boats in the port\n",boats);
}
