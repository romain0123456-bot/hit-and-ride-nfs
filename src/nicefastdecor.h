// The places of missions 13 to 16, the fast town: the neon arches and the parked trams of avenue Jean Médecin, the garden and the gate before
// the Russian cathedral, the gantries of the voie Mathis, and the drift ground before the station. Included by nicecity.h, inside namespace
// nicetown, after nicecentre.h.
#pragma once

namespace fast {
using namespace mon;

static const u8x4 PINK={255,40,150,255},CYAN={40,210,255,255},STEEL={150,156,166,255},DARK={40,42,48,255};
static float3 tint(u8x4 c){ return v3(c.x/255.f,c.y/255.f,c.z/255.f); }
static void lamp(CityGeo&O,float3 p,float reach,u8x4 c,float power){ O.lamps.push_back({make_float4(p,reach),make_float4(tint(c)*power,0),make_float4(0,1,0,-1)}); }
// an arch of light over a way: two posts off its sides, a beam, and neon on both
static void arch(CityGeo&O,float3 mid,float3 across,float half,float high,u8x4 col,bool light){
    const float2 at=simd_make_float2(mid.x,mid.z); Geo&g=O.bPlain[size_t(farBlock(at))],&d=O.bPlain[size_t(nearBlock(at))]; const float3 up=v3(0,1,0);
    const float3 a=mid-across*half,b=mid+across*half;
    for(const float3&p:{a,b}){ tube(g,{p,p+up*high},.14f,.11f,5,DARK,{90,100,0,0}); }
    const float3 in=across*.17f;
    tube(d,{a+in+up*.6f,a+in+up*(high-.2f)},.05f,.05f,4,col,LAMP(110)); tube(d,{b-in+up*.6f,b-in+up*(high-.2f)},.05f,.05f,4,col,LAMP(110));
    const auto crown=[&](float u){ return mid+across*(half*u)+up*(high+1.4f*(1-u*u)); };          // the top is a bow, not a bare bar
    for(int k=0;k<8;k++){ const float u=-1+k*.25f,v=u+.25f; tube(g,{crown(u),crown(v)},.11f,.11f,5,DARK,{90,100,0,0}); tube(g,{crown(u)-up*.24f,crown(v)-up*.24f},.07f,.07f,4,col,LAMP(120));
        tube(d,{crown(u)-up*.24f,crown(u)-up*(.7f+.35f*(k&1))},.025f,.025f,3,col,LAMP(90)); }          // and drops of light hang from it
    if(light) lamp(O,mid+up*(high-1.f),18,col,170);
}

// ---------------------------------------------------------------- avenue Jean Médecin: rails, two trams waiting, arches of light
static void tramSet(const CityGrid&G,CityGeo&O,float2 from,float2 to){
    const float2 d=simd_normalize(to-from); const float len=simd_distance(from,to); const float3 f=v3(d.x,0,d.y),r=v3(-d.y,0,d.x),up=v3(0,1,0); const float yaw=atan2f(-f.z,f.x);
    const u8x4 white={232,234,238,255},glass={122,126,112,255},band={196,44,50,255};
    for(float s=0;s<len-1;s+=6.5f){ const float2 p=from+d*(s+3.1f); const float3 o=v3(p.x,G.elevation(p.x,p.y)+.2f,p.y); Geo&g=O.bPlain[size_t(farBlock(p))],&n=O.bPlain[size_t(nearBlock(p))];          // five short cars and their bellows
        box(g,o+up*.75f,v3(6.1f,.9f,2.4f),yaw,white,{60,110,0,0}); box(g,o+up*1.85f,v3(6.1f,1.3f,2.36f),yaw,glass,GLOW(9)); box(g,o+up*2.42f,v3(5.9f,.10f,2.39f),yaw,{255,236,200,255},GLOW(30)); box(g,o+up*2.85f,v3(6.1f,.7f,2.4f),yaw,white,{60,110,0,0});
        box(n,o+up*1.16f,v3(6.14f,.12f,2.44f),yaw,band,{80,90,0,0}); box(n,o+up*.3f,v3(4.2f,.4f,2.0f),yaw,DARK,{0,200,0,0});
        for(int k=-2;k<=2;k++) for(int side:{-1,1}) box(n,o+f*(k*1.22f)+r*(side*1.2f)+up*1.85f,v3(.1f,1.3f,.06f),yaw,white,{60,110,0,0});
        for(int k=0;k<7;k++) for(int side:{-1,1}) if((k*5+int(s)*3+side)%4){ const float3 q=o+f*((k-3)*.8f+.14f*side)+r*(side*1.19f); box(n,q+up*1.42f,v3(.44f,.42f,.03f),yaw,DARK,{0,200,0,0}); box(n,q+up*1.74f,v3(.2f,.24f,.03f),yaw,DARK,{0,200,0,0}); }          // who sits inside, against the light
        box(n,o+f*3.2f+up*1.6f,v3(.45f,2.7f,2.0f),yaw,DARK,{0,190,0,0}); lamp(O,o+r*2.4f+up*1.6f,8,{255,232,200,255},30); }
    for(float s:{0.f,len}){ const float2 p=from+d*s; const float3 o=v3(p.x,G.elevation(p.x,p.y)+.2f,p.y); Geo&n=O.bPlain[size_t(nearBlock(p))];
        for(int side:{-1,1}) box(n,o+r*(side*.75f)+up*.85f,v3(.12f,.2f,.35f),yaw,s>0?u8x4{255,244,214,255}:u8x4{255,40,30,255},LAMP(140)); }
}
static void avenue(const CityGrid&G,CityGeo&O){
    const auto& mid=medecin::middle(); const float3 up=v3(0,1,0);
    int n=0;
    for(size_t i=0;i+1<mid.size();i++){ const float2 a=mid[i],b=mid[i+1]; const float len=simd_distance(a,b); const float2 d=(b-a)/len,w=simd_make_float2(-d.y,d.x);
        for(float s=0;s<len;s+=4){ const float2 p=a+d*s,q=a+d*std::min(len,s+4);          // four rails, two tracks
            for(float off:{-2.05f,-.65f,.65f,2.05f}){ const float2 u=p+w*off,v=q+w*off,e=w*.06f; const float yu=G.elevation(u.x,u.y)+.22f,yv=G.elevation(v.x,v.y)+.22f;
                quad(O.bPlain[size_t(nearBlock(u))],v3(u.x-e.x,yu,u.y-e.y),v3(u.x+e.x,yu,u.y+e.y),v3(v.x-e.x,yv,v.y-e.y),v3(v.x+e.x,yv,v.y+e.y),STEEL,{40,60,0,0}); } } }
    const auto& posts=niceFastPosts();
    for(size_t i=0;i+1<posts.size()&&posts[i].kind==0;i+=2,n++){ const float2 a=simd_make_float2(posts[i].x,posts[i].z),b=simd_make_float2(posts[i+1].x,posts[i+1].z),m=(a+b)*.5f,w=simd_normalize(b-a);
        arch(O,v3(m.x,G.elevation(m.x,m.y)+.18f,m.y),v3(w.x,0,w.y),12.f,7.2f,n&1?CYAN:PINK,true); }
    for(const auto&t:NICE_TRAMS) tramSet(G,O,simd_make_float2(t[0],t[1]),simd_make_float2(t[2],t[3]));
    printf("nice: %d arches of light on avenue Jean Medecin\n",n);
}

// ---------------------------------------------------------------- the Russian cathedral: cypresses along avenue Nicolas II, a gate with gilt points, lawns and flowers
static void garden(const CityGrid&G,CityGeo&O){
    const NiceMap&M=*G.real; const float2 door=simd_make_float2(-976.f,522.f),street=simd_make_float2(-996.f,436.f); const float2 d=simd_normalize(door-street),w=simd_make_float2(-d.y,d.x); const float len=simd_distance(street,door); const float3 up=v3(0,1,0);
    const u8x4 iron={28,32,36,255},gilt={255,200,88,255},cypress={32,64,38,255};
    for(const auto&c:niceFastPosts()){ if(c.kind!=1) continue; const float2 p=simd_make_float2(c.x,c.z); const float3 o=v3(p.x,G.elevation(p.x,p.y)+.1f,p.y);          // cypresses
        lathe(O.bPlain[size_t(farBlock(p))],o,{simd_make_float2(.25f,.2f),simd_make_float2(.75f,1.2f),simd_make_float2(.85f,2.6f),simd_make_float2(.6f,4.6f),simd_make_float2(.02f,6.4f)},8,[&](int){ return cypress; },{0,220,0,0}); }
    for(int side:{-1,1}){
        for(float s=8;s<len-14;s+=2.2f){ const float2 p=street+d*s+w*(side*5.6f); if(M.inHouse(p.x,p.y)) continue; const float3 o=v3(p.x,G.elevation(p.x,p.y)+.2f,p.y); Geo&g=O.bPlain[size_t(nearBlock(p))];          // a bed of flowers
            box(g,o+up*.08f,v3(1.9f,.16f,.9f),atan2f(-d.y,d.x),{70,110,56,255},{0,210,0,0}); for(int k=0;k<5;k++) blob(g,o+v3(d.x,0,d.y)*(-.7f+k*.35f)+up*.28f,.14f,.12f,5,3,(k+int(s))%3?u8x4{214,48,60,255}:u8x4{244,240,228,255},int(s*7)+k); }
    }
    for(float q=-11;q<=11;q+=.45f){ if(fabsf(q)<3.2f) continue; const float2 p=door-d*8.f+w*q; if(M.inHouse(p.x,p.y)) continue; const float3 o=v3(p.x,G.elevation(p.x,p.y)+.15f,p.y); Geo&g=O.bPlain[size_t(nearBlock(p))];          // the railing and its gate, left open
        tube(g,{o,o+up*1.9f},.03f,.03f,4,iron,{90,100,0,0}); lathe(g,o+up*1.9f,{simd_make_float2(.07f,0),simd_make_float2(.01f,.24f)},5,[&](int){ return gilt; },{180,50,0,0}); }
    for(int side:{-1,1}){ const float2 p=door-d*8.f+w*(side*3.4f); const float3 o=v3(p.x,G.elevation(p.x,p.y)+.15f,p.y); Geo&g=O.bPlain[size_t(farBlock(p))];
        box(g,o+up*1.5f,v3(.8f,3.f,.8f),atan2f(-d.y,d.x),{236,224,200,255},STONE(24)); blob(g,o+up*3.35f,.34f,.4f,8,6,gilt,side+5); lamp(O,o+up*3.4f-v3(d.x,0,d.y)*1.2f,16,{255,206,140,255},90); }
    for(float a:{-.9f,.9f}){ const float2 p=door-d*4.f+w*(a*9.f); lamp(O,v3(p.x,G.elevation(p.x,p.y)+1.2f,p.y),24,{255,214,160,255},150); }          // the front, lit from its foot
}

// ---------------------------------------------------------------- the voie Mathis: an arch of light every 60 m of the run
static void gantries(const CityGrid&G,CityGeo&O){
    const NiceWays*W=niceWays(); if(!W) return;
    const NiceWays::Way*east=nullptr; for(const auto&r:W->ways) if(!east&&hypotf(r.at.front().p.x+2148,r.at.front().p.z+1096)<60) east=&r;          // the same one the run takes
    if(!east) return; float next=860; int n=0;
    for(size_t i=0;i+1<east->at.size();i++){ const auto&a=east->at[i],&b=east->at[i+1]; if(a.s<next||a.s>3300||a.tunnel) continue; next=a.s+60;
        const float2 d=simd_normalize(simd_make_float2(b.p.x-a.p.x,b.p.z-a.p.z)); const bool finish=n==39;          // the last one before the finish is the biggest
        arch(O,a.p+v3(0,.05f,0),v3(-d.y,0,d.x),a.half+.35f,finish?8.f:6.2f,n%3==0?PINK:n%3==1?CYAN:u8x4{150,90,255,255},!(n&1)); n++; }
    printf("nice: %d arches of light on the voie Mathis\n",n);
}

// ---------------------------------------------------------------- the station: the drift ground marked out in neon, cones at its two ends
static void parvis(const CityGrid&G,CityGeo&O){
    const auto& loop=gare::way(); const float3 up=v3(0,1,0); const size_t N=loop.size();
    for(size_t i=0;i<N;i++){ const float2 a=loop[i],b=loop[(i+1)%N]; if(simd_distance(a,b)<.1f) continue; const float2 d=simd_normalize(b-a),w=simd_make_float2(-d.y,d.x)*.12f;
        for(float off:{-3.4f,3.4f}){ const float2 out=simd_make_float2(-d.y,d.x)*off,u=a+out,v=b+out; const float yu=G.elevation(u.x,u.y)+.22f,yv=G.elevation(v.x,v.y)+.22f;
            quad(O.bPlain[size_t(nearBlock(u))],v3(u.x-w.x,yu,u.y-w.y),v3(u.x+w.x,yu,u.y+w.y),v3(v.x-w.x,yv,v.y-w.y),v3(v.x+w.x,yv,v.y+w.y),off<0?PINK:CYAN,LAMP(80)); }
        if(i%8==0){ const float2 p=a+simd_make_float2(-d.y,d.x)*-4.2f; const float3 o=v3(p.x,G.elevation(p.x,p.y)+.18f,p.y); Geo&g=O.bPlain[size_t(nearBlock(p))];          // cones outside the loop
            lathe(g,o,{simd_make_float2(.24f,0),simd_make_float2(.05f,.62f),simd_make_float2(0,.66f)},8,[&](int){ return u8x4{255,120,30,255}; },{60,130,0,0}); } }
    const float2 t=simd_normalize(simd_make_float2(.854f,.520f)),n=simd_make_float2(-t.y,t.x);
    int k=0; for(const auto&c:niceFastPosts()){ if(c.kind!=2) continue; k++; const float2 p=simd_make_float2(c.x,c.z); const float3 o=v3(p.x,G.elevation(p.x,p.y)+.18f,p.y); Geo&g=O.bPlain[size_t(farBlock(p))];          // light posts along the station
        tube(g,{o,o+up*7.f},.09f,.07f,5,DARK,{90,100,0,0}); box(g,o+up*7.05f,v3(1.4f,.14f,.34f),atan2f(-t.y,t.x),k&1?CYAN:PINK,LAMP(150)); lamp(O,o+up*6.4f-v3(n.x,0,n.y)*2.f,22,k&1?CYAN:PINK,200); }
}
}
