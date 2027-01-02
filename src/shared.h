// Included by the C++ game, the Metal shaders and, on Windows, the HLSL shaders and, on Linux, the GLSL shaders.
#ifndef SHARED_H
#define SHARED_H
#ifdef __METAL_VERSION__
#include <metal_stdlib>
using namespace metal;
#define FN static inline
typedef packed_float3 pf3; typedef packed_float2 pf2; typedef uchar4 u8x4;
#elif defined(HLSL)
#define FN
#define uint32_t uint
#define int32_t int
#define fabs abs
typedef float3 pf3; typedef float2 pf2; typedef uint u8x4;          // u8x4: four bytes in one number, taken apart in the shader
#elif defined(GAME_GLSL)          // on Linux: linux/shaders/a_common.glsl has already given GLSL's types these names
#define FN
#define uint32_t uint
#define int32_t int
#define pf3 float3
#define pf2 float2
#define u8x4 uint
#else
#include <simd/simd.h>
#include <cmath>
#include <cstdint>
using namespace simd;
#define FN static inline
struct pf3{ float x,y,z; }; struct pf2{ float x,y; }; struct u8x4{ uint8_t x,y,z,w; };
#endif

// ---- noise that gives identical results on CPU and GPU
#define SKYCUT .5625f          // the part of a sky picture that is kept, from straight up to ten degrees below the horizon
FN float h01(int x,int y){ uint32_t h=uint32_t(x)*374761393u+uint32_t(y)*668265263u; h=(h^(h>>13))*1274126177u; h^=h>>16; return float(h&0xffffffu)/16777216.0f; }
FN float sstep(float a,float b,float x){ float t=(x-a)/(b-a); t=t<0?0.0f:(t>1?1.0f:t); return t*t*(3-2*t); }
FN float lerpf(float a,float b,float t){ return a+(b-a)*t; }
FN float vnoise(float x,float y){
    float fx=floor(x), fy=floor(y); int ix=int(fx), iy=int(fy); float u=x-fx, v=y-fy;
    u=u*u*u*(u*(u*6-15)+10); v=v*v*v*(v*(v*6-15)+10);
    return lerpf(lerpf(h01(ix,iy),h01(ix+1,iy),u),lerpf(h01(ix,iy+1),h01(ix+1,iy+1),u),v);
}
FN float fbm(float x,float y,int oct){ float s=0,a=.5f; for(int i=0;i<oct;i++){ s+=a*(vnoise(x,y)-.5f); float t=x*1.6f-y*1.2f; y=x*1.2f+y*1.6f+7.3f; x=t+3.1f; a*=.5f; } return s; }
FN float ridge(float x,float y,int oct){ float s=0,a=.5f,w=1; for(int i=0;i<oct;i++){ float n=1-fabs(vnoise(x,y)*2-1); n*=n; s+=a*n*w; w=n; float t=x*1.6f-y*1.2f; y=x*1.2f+y*1.6f+7.3f; x=t+3.1f; a*=.5f; } return s; }

#if defined(HLSL)||defined(GAME_GLSL)
#define COAST 0
#define DESERT 1
#define ALPINE 2
#define CITY 3
#else
enum Biome { COAST=0, DESERT=1, ALPINE=2, CITY=3 };
#endif
#define VERGE 1.3f                     // gravel strip outside the edge line, part of the road mesh
#define H_MIN -20.0f                   // the height map stores 0..1 between these
#define H_RANGE 520.0f
#define RD_MAX 64.0f                   // distance to the road is stored up to here
// small bumps the 2 m height map is too coarse for; none on or beside the road
FN float detail(float x,float z,float roadDist,float edge){ return ((vnoise(x*.45f,z*.45f)-.5f)*.26f+(vnoise(x*1.3f+7,z*1.3f)-.5f)*.09f)*sstep(edge+1.5f,edge+6,roadDist); }

struct Vtx { pf3 p, n; pf2 uv; u8x4 col, mr, jn, wt; };       // mr = metal, rough, clear coat, kind (255 = lamp, 200 = takes the paint colour)
struct Frame {
    float4x4 viewProj, viewProjNJ, prevViewProjNJ, invViewProj, shadow[3];
    float4 eye, prevEye;           // w = time
    float4 sun, sunCol;            // sun.w = sky rotation, sunCol.w = night 0..1
    float4 right, up, fwd;
    float4 res;                    // output width, height, 1/width, 1/height
    float4 inres;                  // the same for the smaller picture we light, before upscaling
    float4 jitter;                 // xy jitter in pixels, z frame number, w rain intensity
    float4 map;                    // world x,z of the map corner, 1/size, metres per texel
    float4 look;                   // wetness, haze, exposure, menu blur
    float4 sunSky;                 // where the sun is in the sky photo (the light itself comes from a little higher), amount of valley mist
    float4 fill;                   // strength of the light from the sky, colour left in the sky, colour left in its light, simulation seconds
    float4 grade;                  // colour of the sky round the sun, brightness of the sky
    float4 lampSh;                 // which still lamps cast shadows of the riders (night only)
    float4 roof;                   // the covered stretch of the road: from, to (metres), brightness of the sky under it
    float4 roadc;                  // half width, length of the lap, biome, texture lod bias
    float4 art;                    // for films about how it works: x = 1: only the triangles, as a drawing; x = 2: every flat tree in orange
    float4 weather;                // effects budget, integrated visor motion, airflow, outdoor rainfall
    float4 relief;                 // terrain visibility weights for the baked sun directions
    float4 skyZ;                   // live 24h cycle procedural zenith sky RGB, w = dynamic sky mix (0..1)
    float4 skyH;                   // live 24h cycle procedural horizon sky RGB, w = night starfield amount (0..1)
    float4 dial;                   // the hands of the town's clocks, in radians from twelve: hours, minutes
};
struct Light { float4 posR; float4 col; float4 dir; };         // position + reach, colour, direction + cosine of the cone (-1 = all round)
struct Obj { float4x4 model, prev; float4 tint, tint2; int32_t tex, kind, skinned, pad; };
struct Sprite { float4 pos; float4 col; float4 misc; };         // position + size, colour + opacity, turn, kind (0 smoke, 1 glow, 2 spark, 3 dark patch on the ground: colour = the ground's normal), stretch, seed
// The workshop: a photograph of the room with the bike drawn into it (light: studio_fs).
struct StudioU {
    float4x4 viewProj, invViewProj;
    float4 eye;                 // xyz; w = which light: 0 neon, 1 white, 2 neon only
    float4 image;               // from the screen (-1..1) to the photograph: uv = ndc*xy + zw
    float4 size;                // xy = pixels of the drawing of the bike
    float4 rear, front;         // where the tyres stand; front.w = how much of the floor effects is there
    float4 neon;                // under-glow colour, w = its pulse
    float4 glow[6], glowCol[6]; // small lights on the bike: position + radius, colour
};
struct UIV { float2 pos, uv; float4 col; float4 box; float4 kind; };   // box = half size, radius, softness; kind.x = 0 shape, 1 letters, 2 picture
struct Inst { float4 posScale; float4 rot; };                 // yaw in rot.x, tilt in y,z, random in w
struct ImpInfo { float halfW, y0, height; int32_t layer; float4 tint; };                 // a plant's size, its first picture, its colour
struct FloraU { float2 centre; float cell; int32_t side; int32_t first, kinds; float reach, nearRoad; float lo, hi, lod0, lod1; float slope, zoom; int32_t family, pad; };      // one family of plants on one grid
struct FloraDraw { uint32_t list, count, cap, mesh; };

// Shared by the CPU and the two renderers. Opposite directions share
// one phase. Each change includes a full second of red on both axes.
// The return value also indexes the lamp from top to bottom.
FN int trafficLens(float seconds,int group){
    // Closed races use their own racing line, so the signals flash amber.
    if(seconds<0.f) return int(-seconds*2.f)%2==0?1:-1;
    int second=(int(seconds)+7*(group/2)+14*(group%2))%28;
    return second<10?2:(second<13?1:0);
}
#define SIGNAL_TAG 210
#define SIGNAL_STOP 20.f
#define MEET_LED 240
#define WHEEL_RIG 11

// Shared by the gallery mesh, rain, visor, road, haptics and reverb.
#define MATHIS_WEST -190.f
#define MATHIS_EAST 140.f
FN float mathisZ(float x) { return 185.f+x*(x<0.f?20.f/245.f:25.f/370.f); }
FN float mathisHalf(float x) { return fabs(x)<18.f?17.f:11.f; }
FN bool mathisRoof(float x,float z) {
    return x>=MATHIS_WEST&&x<=MATHIS_EAST&&fabs(z-mathisZ(x))<=mathisHalf(x);
}

FN bool cityShelter(float x,float z) {
    const bool cornicheTun = (x >= 1420.f && x <= 1830.f && fabs(z - (-482.f)) < 42.f);

    const float a8Z    = 520.f + (260.f - 520.f) * ((x - 1460.f) / 560.f);
    const bool a8Tun       = (x >= 1610.f && x <= 1940.f && fabs(z - a8Z) < 36.f);
    return cornicheTun || mathisRoof(x,z) || a8Tun;
}

// The Promenade des Anglais in the 1:1 town: where its seaward kerb runs, one number every 100 m from Magnan to the Quai des Etats-Unis.
#if defined(__METAL_VERSION__)
constant float PROM_KERB[32]={-1244.6f,-1168.8f,-1094.5f,-1021.7f,-968.0f,-919.0f,-870.9f,-824.7f,-777.5f,-728.9f,-687.9f,-657.0f,-625.8f,-595.5f,-564.9f,-534.2f,-513.3f,-492.8f,-481.4f,-471.1f,-465.3f,-459.4f,-454.9f,-446.9f,-437.9f,-430.3f,-431.6f,-429.7f,-432.5f,-444.0f,-460.1f,-488.2f};
#else
const float PROM_KERB[32]={-1244.6f,-1168.8f,-1094.5f,-1021.7f,-968.0f,-919.0f,-870.9f,-824.7f,-777.5f,-728.9f,-687.9f,-657.0f,-625.8f,-595.5f,-564.9f,-534.2f,-513.3f,-492.8f,-481.4f,-471.1f,-465.3f,-459.4f,-454.9f,-446.9f,-437.9f,-430.3f,-431.6f,-429.7f,-432.5f,-444.0f,-460.1f,-488.2f};
#endif
FN float promKerb(float x){ float u=(x+2100.f)*.01f; u=u<0.f?0.f:u>30.999f?30.999f:u; int i=int(u); return lerpf(PROM_KERB[i],PROM_KERB[i+1],u-float(i)); }
FN bool onPromenade(float x,float z){ float d=z-promKerb(x); return x>-2100.f&&x<1000.f&&d>-26.f&&d<40.f; }          // red ground
FN bool onMassena(float x,float z){ return fabs(x-346.f)<62.f&&fabs(z+172.f)<92.f; }          // black and white squares
// The old town of Azura Bay: between boulevard Jean-Jaurès, the Cours Saleya, the Castle hill and Place Garibaldi (game metres).
FN bool oldTownAt(float x,float z){ return x>560.f&&x<1000.f&&z>-405.f&&z<-40.f&&z<-255.f+.4515f*(x-373.f)-8.f; }
// Same rain, rock and lighting functions in Metal and Vulkan. These use the
// existing G-buffer and noise channels, without allocating a wetness texture.
#if defined(__METAL_VERSION__) || defined(GAME_GLSL)
// Its paving: small rounded setts in courses. s, d = across and along the courses, metres on the ground.
// x = shade of the stone here, y and z = how its face leans along s and d, w = which tone of stone (0..1)
FN float4 oldSetts(float s,float d,float dotSize){
    float fade=1.f-sstep(.020f,.085f,dotSize), w=.135f, h=.145f;
    float row=floor(s/h), shift=row*.5f+h01(int(row),5)*.3f, u=d/w+shift, col=floor(u), fx=u-col-.5f, fy=s/h-row-.5f;
    float edge=min((.5f-fabs(fx))*w,(.5f-fabs(fy))*h), joint=1.f-sstep(.004f,.012f+dotSize*.5f,edge), tone=h01(int(col)+301,int(row)+17);
    float shade=lerpf(.86f,(1.f-.55f*joint)*(.80f+.40f*tone),fade);
    return float4(shade,fy*fy*fy*5.f*fade,fx*fx*fx*5.f*fade,h01(int(row)+71,int(col)+7));
}
FN float reliefLight(float4 heights,float4 weights,float y,float softness){
    float4 v=clamp((float4(y)-heights)*(.5f/softness)+.5f,0.f,1.f);
    return dot(weights,v*v*(3.f-2.f*v));
}

// Projected cloud deck evaluated in the existing half-resolution air pass.
// Return scattered radiance and transmission so the disc can slip behind it.
FN float4 cloudLayer(float3 n,float lee,float3 horizon,float3 zenith,float3 key,
                     float alignment,float elevation,float night,float rain){
    float density=n.x*.65f+n.y*.25f+n.z*.10f+rain*.20f;
    float cover=sstep(.54f-.08f*rain,.70f-.06f*rain,density)*sstep(.010f,.18f,elevation);
    float rim=clamp(.48f+3.2f*(n.x-lee),0.f,1.f);
    float light=sstep(.68f,.998f,alignment);
    float3 dayWhite=mix(horizon*1.12f+float3(.22f,.24f,.26f),float3(.96f,.97f,.99f),.62f);
    float3 base=mix(dayWhite*(1.f-.42f*rain),mix(horizon,zenith,.55f)*(.52f-.22f*rain),sstep(.20f,.75f,night));
    float3 edge=key*(.055f+.095f*light)*(.22f+.78f*rim)*(1.f-.82f*night);
    float3 cloud=base+edge*(1.f-.50f*sstep(.65f,.88f,density));
    return float4(cloud*cover,1.f-cover*(.72f+.22f*rain));
}

// The last touch of colour, after the film curve. Midday: clear shadows, a little more contrast. Low sun: gold in
// the lights, violet in the darks. Night: deep blue darks, neon left alone. l = brightness of c, sunY = height of the sun.
FN float3 mood(float3 c,float l,float sunY,float night){
    float day=(1.f-sstep(.20f,.60f,night))*sstep(.28f,.62f,sunY), low=(1.f-sstep(.60f,.95f,night))*(1.f-sstep(.28f,.62f,sunY));
    float dark=1.f-sstep(.0f,.34f,l), high=sstep(.30f,.80f,l);
    c*=mix(float3(1.f),float3(1.01f,1.0f,1.0f),day*dark)*mix(float3(1.f),float3(1.02f,1.005f,.975f),day*high);
    c*=mix(float3(1.f),float3(.98f,.94f,1.10f),low*dark)*mix(float3(1.f),float3(1.06f,1.005f,.90f),low*high);
    return mix(c,c*c*(3.f-2.f*c),mix(.26f,.42f,day));
}

// Light that the air itself throws back from one lamp along a view ray, worked out in one go: no steps, so no grain.
// The piece of the ray inside the reach (and inside the cone) is found first, then 1/r2 is summed over it with two arc tangents.
FN float3 lampAir(Light l,float3 eye,float3 vd,float dist){
    float3 o=l.posR.xyz-eye; float b=dot(o,vd), h2=max(dot(o,o)-b*b,0.f), R2=l.posR.w*l.posR.w; if(h2>=R2) return float3(0.f);
    float reach=sqrt(R2-h2), t0=max(0.f,b-reach), t1=min(dist,b+reach), k=1.f-h2/R2, soft=.35f; if(t1<=t0) return float3(0.f);
    if(l.dir.w>-.9f){
        float cs=l.dir.w>.6f?.955f:.60f, dv=dot(l.dir.xyz,vd), dm=-dot(l.dir.xyz,o), A=dv*dv-cs*cs, B=dm*dv+cs*cs*b, C=dm*dm-cs*cs*dot(o,o), q=B*B-A*C; if(q<=0.f) return float3(0.f);
        if(fabs(A)<1e-4f) A=1e-4f; float s=sqrt(q), r0=(-B-s)/A, r1=(-B+s)/A, lo=min(r0,r1), hi=max(r0,r1);
        if(A<0.f){ t0=max(t0,lo); t1=min(t1,hi); } else if(dv>0.f) t0=max(t0,hi); else t1=min(t1,lo);
        if(t1<=t0) return float3(0.f);
        float tm=clamp(b,t0,t1); tm=mix(tm,(t0+t1)*.5f,.35f); float3 m=vd*tm-o; float r=max(length(m),.05f); k*=sstep(cs,mix(cs,1.f,l.dir.w>.6f?1.f:.42f),dot(m,l.dir.xyz)/r)*max(0.f,1.f-r*r/R2);       // the edge of the cone is soft
        soft=l.dir.w>.6f?1.1f:.5f; if(l.dir.w>.6f) k*=.60f*(1.f-.72f*sstep(.80f,.995f,dv))+1.3f*pow(clamp(.5f-.5f*dv,0.f,1.f),3.f);          // a headlight that comes towards us glares in the damp air
    }
    float h=sqrt(h2+soft); if(l.dir.w<=-.9f) k*=.72f; return l.col.rgb*(k*k*((atan((t1-b)/h)-atan((t0-b)/h))/h+(l.dir.w>.6f?.011f*min(t1-t0,26.f):0.f)));          // a headlight is a focused beam: it carries further than 1/r2
}
// The flame of an exhaust mirrored by wet ground. Flames are drawn after the light, so the mirror in the light pass never sees them: here the mirrored
// line of sight is measured against the flame itself, a line from the pipe (posR, dir) as wide as -dir.w-2. Still water shows its shape, damp tarmac draws it out into a streak towards the eye.
FN float3 flameMirror(Light l,float3 w,float3 R,float rough,float t){
    float3 d=l.dir.xyz, p=w-l.posR.xyz; float dd=max(dot(d,d),1e-4f), rd=dot(R,d), b=dot(R,p), c=dot(d,p);
    float u=clamp((c-rd*b)/max(dd-rd*rd,1e-4f),0.f,1.f), s=max(u*rd-b,0.f); u=clamp((c+s*rd)/dd,0.f,1.f);
    float3 q=p+R*s-d*u; float a=rough*rough; q.y/=1.f+7.f*sstep(.02f,.22f,a);
    float wid=(-2.f-l.dir.w)*(.55f+1.9f*u*(1.f-u))*(.70f+.60f*vnoise(u*4.f-t*11.f,t*7.f)), r=wid+s*a*.55f, g=exp(-dot(q,q)/(r*r))*wid/r;
    float top=max(l.col.r,max(l.col.g,l.col.b)); float3 tint=l.col.rgb/max(top,1e-3f);
    return (tint*(1.f-.55f*u)+float3(1.f,.9f,.8f)*(.35f*exp(-u*6.f)))*(g*l.col.w*4.2f);
}
// The path of light under a low sun or moon. Near waves make their own sparkles; further out the slopes are smaller than a dot and only their spread is left.
FN float seaGlitter(float3 N,float3 V,float3 L,float dist,float2 w,float t){
    float far=sstep(20.f,420.f,dist), a=mix(.055f,.20f,far); float3 n=normalize(mix(N,float3(0.f,1.f,0.f),.55f*far)), H=normalize(L+V); float nh=clamp(dot(n,H),0.f,1.f), a2=a*a, d=nh*nh*(a2-1.f)+1.f;
    float s=exp2(-floor(log2(max(dist,8.f)*.0105f))), g=vnoise((w.x*.83f+w.y*.56f)*s+t*.9f,(w.y*.83f-w.x*.56f)*s*.55f-t*.5f)*.56f+vnoise((w.x*.42f-w.y*.91f)*s*1.7f-t*.7f,(w.y*.42f+w.x*.91f)*s*1.2f+t*.6f)*.44f;          // flecks a few dots wide at every distance
    return min(a2/(3.1416f*d*d),30.f)*mix(1.f,sstep(.46f,.74f,g)*2.6f,.75f)*clamp(dot(float3(0.f,1.f,0.f),L)*4.f,0.f,1.f);
}

// The bay of Nice seen from the quay or from the hill above it. Everything below is worked out from the place alone, so the waves need no geometry.
// Shadows of the clouds on the water and, from up high, on the town: they drift with the wind. 1 = sun, .4 = under a thick cloud
FN float cloudShade(float3 w,float3 L,float t){
    float k=(700.f-w.y)/max(L.y,.25f); float2 q=w.xz+L.xz*k+float2(7.f,2.1f)*t;
    float n=.60f*vnoise(q.x/640.f,q.y/640.f)+.28f*vnoise(q.x/236.f+9.f,q.y/236.f)+.12f*vnoise(q.x/88.f,q.y/88.f+5.f);
    return 1.f-.58f*sstep(.50f,.66f,n);
}
// What lies under the clear water, one look for the whole coast: wet pebbles at the edge, pale sand further out, and dark meadows of sea grass with clean edges. px = metres a dot covers
FN float3 seaFloor(float2 q,float shore,float px){
    float big=vnoise(q.x/31.f,q.y/31.f), mid=vnoise(q.x/9.f+40.f,q.y/9.f), near_=sstep(.55f,.12f,px), stone=vnoise(q.x*4.3f,q.y*4.3f), grit=vnoise(q.x*10.5f+3.f,q.y*10.5f);
    float3 peb=float3(.215f,.200f,.165f)*(.78f+.40f*mid)*mix(1.f,.40f+1.05f*stone*stone+.45f*grit,near_), sand=float3(.300f,.275f,.205f)*(.82f+.30f*mid);
    float wide_=vnoise(q.x/104.f+2.f,q.y/76.f)*.62f+big*.26f+mid*.12f;
    float3 floor_=mix(peb,sand,sstep(16.f,46.f,shore+14.f*(mid-.5f)));
    float weed=sstep(.505f,.545f,wide_)*sstep(24.f,44.f,shore+22.f*(big-.5f)), rock=sstep(.66f,.72f,big*.6f+mid*.4f)*sstep(5.f,12.f,shore);
    return mix(floor_,float3(.030f,.052f,.040f)*(.7f+.7f*mid),max(weed,rock*.75f));
}
// The light that comes back up out of the water: the floor seen through depth metres, reds lost first, and the blue that the water itself throws back. down, sun = how steeply we look and the sun shines into it
FN float3 seaBody(float3 floor_,float depth,float down,float sun){
    float path=depth*(1.f/max(down,.66f)+1.f/max(sun,.66f));
    float3 k=float3(.300f,.066f,.050f), gone=float3(exp(-k.x*path),exp(-k.y*path),exp(-k.z*path)), deep_=float3(.0022f,.0560f,.1280f), teal=float3(.0045f,.0860f,.0880f);
    float3 self_=mix(teal,deep_,sstep(5.f,24.f,path)); return floor_*gone+self_*(float3(1.f)-float3(exp(-.10f*path),exp(-.085f*path),exp(-.075f*path)));
}
// The web of light that the ripples throw on a shallow floor
FN float sunWeb(float2 p,float t){
    float2 q=p+float2(vnoise(p.x*.55f+t*.22f,p.y*.55f),vnoise(p.x*.55f+9.f,p.y*.55f-t*.19f))*1.7f, r=float2(q.x*.80f-q.y*.60f,q.x*.60f+q.y*.80f);
    float a=fabs(vnoise(q.x*1.35f+t*.4f,q.y*1.35f)-.5f)*2.f, b=fabs(vnoise(r.x*1.75f-t*.5f,r.y*1.75f+7.f)-.5f)*2.f, w=clamp(1.f-1.5f*min(a,b)-.35f*max(a,b),0.f,1.f); return w*w*w;
}
// White horses: every cell of the sea has one wave that now and then breaks, throws a short white crest and leaves a fading patch. px = metres a dot covers, across and away from the eye
FN float whiteHorses(float2 p,float t,float gust,float rag,float px){
    float foam=0.f;
    for(int k=0;k<2;k++){
        float an=k==0?1.02f:1.30f, cs=cos(an), sn=sin(an); float2 S=k==0?float2(34.f,19.f):float2(21.f,12.f), q=float2(p.x*cs+p.y*sn,p.y*cs-p.x*sn); q.y+=t*(k==0?2.1f:1.5f);
        q/=S; float2 c=floor(q); float off=h01(int(c.y),31+k*7); q.x+=off; c=floor(q); int a=int(c.x)+k*517, b=int(c.y);
        float h=h01(a,b), turn=t*(.055f+.05f*h)+h*9.f, ph=fract(turn); if(h01(a*3+int(floor(turn)),b*5+11)>.80f*gust) continue;
        float2 d=(fract(q)-.5f-.36f*float2(h01(a+7,b)-.5f,h01(a,b+13)-.5f))*S; float age=sstep(.0f,.10f,ph), len=(2.0f+6.5f*h*h)*(.5f+.5f*age)*(k==0?1.3f:.8f), wid=.34f+1.3f*ph;
        d.y+=.05f*d.x*d.x/len; float see=max(wid,px*.55f);
        float r=length(float2(d.x/max(len,px*.3f),d.y/see)); foam=max(foam,sstep(1.05f,.35f,r+(rag-.5f)*1.5f)*age*sstep(1.f,.30f,ph)*min(1.f,1.6f*wid/see));
    }
    return foam;
}
// The edge of a calm sea. shore = metres to the water's edge, along = metres along the beach. x = foam: a thin lace that runs up and back, and now and then a low wave that tips over; y = how steep the front of that wave is here
FN float2 breakers(float shore,float along,float t,float rag,float fine){
    float s=shore+2.6f*vnoise(along/21.f,t*.06f)+.9f*vnoise(along/5.f,7.f+t*.10f), run=s/11.5f+t/6.8f, id=floor(run), ph=run-id;
    float some=sstep(.34f,.62f,vnoise(along/44.f+id*3.7f,id*1.9f)*.7f+.42f*h01(int(id),77)), zone=sstep(13.f,4.5f,s);
    float crest=sstep(.16f,.02f,ph)*sstep(.0f,.02f,ph), wash=sstep(.60f,.04f,ph)*sstep(.50f,.74f,fine*.65f+rag*.5f);
    float edge=1.5f+1.1f*sin(t*.92f+vnoise(along/26.f,3.f)*9.f)+.8f*vnoise(along/3.1f,t*.13f), lace=sstep(.75f,.10f,fabs(shore-edge+(rag-.5f)*1.3f))*sstep(.30f,.62f,fine*.6f+rag*.45f)+sstep(edge,0.f,shore)*sstep(.50f,.72f,fine*.7f+rag*.35f)*.6f;
    return float2(clamp(max(zone*some*max(crest*(.45f+.8f*rag),wash*.55f),lace),0.f,1.f),(sstep(.0f,.12f,ph)*sstep(.42f,.12f,ph)*1.3f-.22f)*sstep(38.f,6.f,s)*(.35f+.65f*some));
}
FN float bayShore(float x){ return x<-2100.f?PROM_KERB[0]+(x+2100.f)*.80f:promKerb(x); }          // the coast goes on towards the airport
// The lamps of the Promenade and the neon behind them, drawn out on the water after dark: follow the mirrored line of sight to the shore and see which lamp stands there. Waves smear it up and down, hardly sideways
FN float3 shoreLights(float2 p,float3 R,float2 tilt,float t){
    float flat_=max(length(R.xz),.001f), up=max(R.y,0.f)/flat_; float2 d=R.xz/flat_; float s=12.f, last=0.f, f0=p.y-bayShore(p.x); if(f0>0.f) return float3(0.f);
    for(int i=0;i<15;i++){ float2 q=p+d*s; float f1=q.y-bayShore(q.x);
        if(f1>=0.f){ float hit=last+(s-last)*f0/min(f0-f1,-.001f), x=p.x+d.x*hit; if(x>1000.f) return float3(0.f);
            float lean=(up-9.f/hit)*.5f, tall=exp(-lean*lean/.0115f); x+=tilt.x*hit*.10f+tilt.y*5.f;
            float u=x/46.f, c=floor(u), e=(u-c-.5f)*5.2f, h=h01(int(c),401), b=h01(int(floor(x/92.f)),402);
            float3 warm=float3(1.f,.66f,.34f), neon=b<.34f?float3(.14f,.72f,1.f):b<.62f?float3(1.f,.22f,.66f):b<.80f?float3(.40f,.30f,1.f):warm;
            float3 col=warm*(exp(-e*e)*(.25f+1.5f*h*h)+.05f)+neon*.16f*sstep(.35f,.8f,vnoise(x/21.f,3.f)); return col*(tall*(.25f+1.5f*sstep(.30f,.80f,vnoise(p.x*.16f+t*.5f,p.y*.16f-t*.7f)))*sstep(-5200.f,-1500.f,x)*sstep(3300.f,1500.f,hit)/(1.f+hit/700.f)); }
        last=s; f0=f1; s*=1.50f; }
    return float3(0.f);
}

// Rounded beads have a bright rim, a refracted core and a thinning wake.
// Moving the rows in integrated time keeps the pattern continuous at speed.
FN float4 glassDrops(float2 uv,float aspect,float travel,float wind,float rain,float quality){
    float2 center=uv-.5f;
    float edge=sstep(.08f,.50f,length(center*float2(1.25f,1.f)));
    float coverage=rain*mix(.17f,1.f,edge);
    float4 result=float4(0.f);
    if(coverage<.012f) return result;
    for(int layer=0;layer<2;layer++){
        float sc=layer==0?13.f:28.f;
        float2 p=center*float2(aspect,1.f)*sc;
        // The curved visor channels the water towards the sides.
        p.y+=fabs(center.x)*wind*1.35f;
        int col=int(floor(p.x))+layer*171;
        p.y-=travel*(.43f+.74f*h01(col,9)) + 6.f*h01(col,37);
        int row=int(floor(p.y));
        float seed=h01(col,row);
        if(seed<.53f) continue;
        float2 q=fract(p)-.5f;
        q.x-=(h01(col+31,row)-.5f)*.48f;
        q.y-=.13f;
        q.x+=q.y*wind*center.x*.36f;
        float rad=.074f+.098f*h01(row,col+19);
        float2 d=q*float2(1.1f,1.f-.37f*wind)/rad;
        float r2=dot(d,d);
        float bead=1.f-sstep(.63f,1.12f,r2);
        float tail=(1.f-sstep(.04f,.32f,fabs(d.x)))*sstep(-.58f,-.09f,q.y)*sstep(.02f,.13f,-q.y);
        float opacity=coverage*(layer==0?1.f:.42f+.32f*quality);
        float rim=bead*sstep(.24f,.86f,r2);
        float glint=rim*clamp(.38f-.65f*d.y-.28f*d.x,0.f,1.f);
        result.xy-=d*opacity*(bead+.21f*tail)*float2(1.f/aspect,1.f)*(.68f*rad/sc);
        result.z+=opacity*(glint*.60f+tail*.045f);
        result.w+=opacity*(bead*.15f+tail*.08f);
    }
    return result;
}

// Night colours of the town: 0..1 picks a tube of neon, from hot pink to amber.
FN float3 neonHue(float h){
    return h<.22f?float3(1.f,.05f,.40f):h<.42f?float3(.03f,.58f,1.f):h<.60f?float3(.40f,.09f,1.f):
           h<.74f?float3(1.f,.27f,.02f):h<.86f?float3(.05f,.16f,1.f):h<.93f?float3(.04f,1.f,.42f):float3(1.f,.70f,.36f);
}
// Ground of two famous places: the worn pink-brown asphalt of the Promenade, and the chequered slabs of Place Massena.
FN float3 promFloor(float2 w,float3 fine,float3 large){ float grain=.18f*(vnoise(w.x*41.f,w.y*41.f)-.5f)+.10f*(vnoise(w.x*9.f,w.y*9.f)-.5f); return float3(.262f,.150f,.115f)*(.93f+.12f*fine.y+.14f*large.x+grain); }
FN float3 massenaFloor(float2 w,float dist){
    float2 g=float2(w.x*.9455f+w.y*.3256f,w.y*.9455f-w.x*.3256f)/2.1f, c=floor(g), e=fabs(fract(g)-.5f); float odd=fract((c.x+c.y)*.5f)*2.f, far=sstep(90.f,260.f,dist), joint=sstep(.480f,.492f,max(e.x,e.y))*(1.f-sstep(12.f,36.f,dist));
    return mix(mix(float3(.315f,.300f,.275f),float3(.088f,.086f,.086f),odd),float3(.215f,.208f,.196f),far)*(1.f-.45f*joint)*(.93f+.14f*h01(int(c.x),int(c.y)));
}
FN float cover(float d,float dotSize){ return clamp(.5f-d/max(dotSize,.004f),0.f,1.f); }        // d = metres outside the edge
// The mouldings of a Nice house front: window surrounds, hoods and pediments, string courses, pilasters, drafted stone.
// q = metres from the middle of the bay and from the floor; hw,y0,y1 = the window. x = cream stone over the paint, y = shade, z = leans to the sky (+) or the street (-)
FN float3 niceMoulding(float2 q,float hw,float y0,float y1,int level,int levels,float bay,float tall,int bayId,int seed,float dotSize){
    float cx=fabs(q.x), kind=h01(seed,311), wide=hw+.25f, lo=y1+.19f, hi=min(y1+.33f,tall-.04f), stone=0.f, shade=1.f, lean=0.f;
    stone=cover(max(cx-hw,max(y0-q.y,q.y-y1))-.13f,dotSize);
    if(level<2||kind<.5f){
        float hood=cover(max(cx-wide,max(lo-q.y,q.y-hi)),dotSize); stone=max(stone,hood); lean+=.35f*hood*(q.y>(lo+hi)*.5f?1.f:-.6f);
        shade*=1.f-.38f*cover(max(cx-wide,max(lo-.13f-q.y,q.y-lo)),dotSize);
    }
    if(level==1&&kind>.42f&&hi+.30f<tall){
        float u=min(cx/wide,1.f), top=hi+(kind>.75f||(bayId&1)==0?.34f*(1.f-u):.30f*sqrt(1.f-u*u)), in_=cover(max(hi-q.y,q.y-top),dotSize);
        stone=max(stone,in_); shade*=1.f-.30f*in_*cover(q.y-top+.09f,dotSize);
    }
    if(level==0||level==levels-1||kind<.35f){ float s=cover(q.y-.16f,dotSize); stone=max(stone,s); lean+=.30f*s*(q.y>.09f?1.f:-.6f); }
    shade*=1.f-.28f*cover(tall-.10f-q.y,dotSize);
    if(kind>.66f){ float s=cover(bay*.5f-cx-.15f,dotSize); stone=max(stone,s); }
    if(level==0&&kind>.25f&&kind<.66f){ float j=fabs(fract(q.y/.42f)-.5f)*.42f; shade*=1.f-.35f*cover(j-.016f,dotSize)*(1.f-stone); }
    return float3(stone,shade,lean);
}
// The ground floor of a house without a shop. q = metres from the middle of the bay and from the pavement.
// x = what it is (0 paint, 1 cream stone, 2 grey plinth, 3 door, 4 dark glass, 5 iron, 6 glass with the hall lit behind it), y = shade
FN float2 niceGround(float2 q,float bay,float gh,int bayId,int seed,float dotSize){
    float h=h01(bayId+seed*19,321), cx=fabs(q.x), shade=1.f; bool door=h<.20f, garage=h>.90f&&bay>2.4f;
    float hw=door?min(.72f,bay*.34f):garage?min(1.25f,bay*.44f):min(.50f,bay*.25f), lo=door||garage?0.f:1.15f, hi=min(door?2.95f:garage?2.35f:2.55f,gh-.55f);
    float out_=max(cx-hw,max(lo-q.y,q.y-hi));
    if(out_<0.f){
        float top=min(.5f,max(0.f,(hi-q.y)*2.5f)); shade=.62f+.38f*clamp(min(hw-cx,top)/.12f,0.f,1.f);
        if(door){ if(q.y>2.2f) return float2(fabs(q.y-2.24f)<.04f||cx<.025f?5.f:6.f,shade); float p=fabs(fract(q.y/.73f)-.5f); return float2(3.f,shade*(cx<.015f?.35f:p>.42f||cx>hw-.12f||cx<.12f?1.f:.74f)); }
        if(garage) return float2(3.f,shade*mix(.70f+.30f*clamp(fabs(fract(q.y/.11f)-.5f)*6.f,0.f,1.f),.9f,clamp(dotSize/.08f,0.f,1.f)));
        if(h>.55f) return float2(3.f,shade*mix(.62f+.38f*clamp(fract(q.y/.075f)*2.f,0.f,1.f),.85f,clamp(dotSize/.06f,0.f,1.f))*(cx<.015f?.4f:1.f));
        if(fabs(fract(q.x/.13f)-.5f)*.13f<.011f||fabs(fract(q.y/.60f)-.5f)*.60f<.012f) return float2(5.f,1.f);
        return float2(4.f,shade);
    }
    if(out_<.14f||q.y>gh-.20f) return float2(1.f,1.f);
    float j=min(fabs(fract(q.y/.46f)-.5f),.5f); j=(.5f-j)*.46f; shade=1.f-.34f*cover(j-.014f,dotSize)*(h01(seed,323)<.6f?1.f:0.f);
    return float2(q.y<.62f?2.f:0.f,shade);
}
// A church wall: one tall pointed window to a bay in tiers of 11 m, between buttresses. x = what it is (0 wall, 1 pale stone, 2 stained glass), y = shade
FN float2 niceChurch(float2 q,float bay,int tiers){
    float cx=fabs(q.x), tier=floor(q.y/11.f), y=q.y-tier*11.f, hw=min(.85f,bay*.24f), lo=3.1f, spring=7.2f;
    if(bay*.5f-cx<.30f) return float2(1.f,1.f); if(bay*.5f-cx<.42f) return float2(0.f,.62f);
    if(y<.34f||q.y<.9f) return float2(1.f,.92f); if(tier<0.f||tier>=float(tiers)||y<lo-.25f) return float2(0.f,1.f);
    float u=max(0.f,(y-spring)/1.9f), in_=hw*(1.f-u*u); if(u>1.12f) return float2(0.f,1.f);
    if(cx>in_+.20f||y<lo) return float2(y<lo&&cx<hw+.25f?1.f:0.f,1.f); if(cx>in_||u>1.f) return float2(1.f,1.f);
    return float2(cx<.04f||fabs(fract(y/1.02f)-.5f)>.47f?1.f:2.f,cx>in_-.10f?.5f:.8f);
}
// A house front after dark: projectors at the foot of the wall throw columns of light up between the windows,
// and tubes of light run along the cornice and over the shops. p = metres along and up the wall, dot = metres covered by one dot of the picture.
FN float3 nightFront(float2 p,float bay,float shopTop,float roof,int seed,float dotSize,float3 paint){
    float y=p.y-shopTop, tall=roof-shopTop; float3 sum=float3(0.f); if(y<-.1f||tall<2.f) return sum;
    float pick=h01(seed,301), hue=h01(seed,302); float3 col=pick<.34f?float3(1.f,.60f,.26f):neonHue(hue);
    if(pick<.72f&&y>0.f){
        float step2=max(bay*2.f,4.6f), d=(fract(p.x/step2)-.5f)*step2, wide=.20f+.20f*y;
        float soft=clamp(dotSize/step2*2.f,0.f,1.f), cone=exp(-d*d/(wide*wide)), even=min(1.f,wide*1.77f/step2);
        sum+=col*(paint*.75f+float3(.03f))*(mix(cone,even,soft)*(2.6f/(1.f+.050f*y*y))+.13f)*sstep(roof+.6f,roof-.2f,p.y);
    }
    if(h01(seed,303)<.46f){
        float3 tube=neonHue(h01(seed,304)); float a=fabs(p.y-roof), b=fabs(y-.16f), d=min(a,b), half_=.045f;
        float line=clamp((half_-d)/max(dotSize,.004f)+.5f,0.f,1.f)*min(1.f,2.f*half_/max(dotSize,.001f));
        sum+=tube*(line*5.5f+(exp(-a*1.6f)+exp(-b*1.6f))*.42f*(paint+float3(.04f)));
    }
    return sum;
}

// xyz = damp asphalt, pooled water, polished film. Gutter drainage, wheel
// paths, patched asphalt and aggregate break up long specular streaks.
FN float3 roadWater(float wet,float3 large,float3 small,float run,float tracks,
                    float gutter,float repairs,float slope){
    float damp=clamp(wet*(.96f+.30f*large.y+.14f*small.x),0.f,1.f);
    float basin=.53f+.60f*large.y+.40f*large.x+.05f*small.z+.10f*run;
    basin+=.18f*gutter-.18f*tracks-.12f*repairs;
    float pool=sstep(.42f,.62f,basin+.72f*(wet-.78f))*sstep(.30f,.74f,wet);
    pool*=1.f-sstep(.0015f,.015f,slope);
    float film=clamp(damp*(.82f+.16f*tracks+.10f*run)+pool*.28f,0.f,1.f);
    return float3(damp,pool,film);
}
#endif
#endif
