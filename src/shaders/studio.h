// The workshop of the shops: a photograph of the room, with the bike drawn into it. One text for Metal and Vulkan.
// The surfaces of the bike were written down like everywhere else; here they are lit by the lamps and neon signs of the room,
// and the floor of the photograph gets the shadow, the coloured glow and the reflection of the bike. World = metres as the
// camera of the photograph saw them: it stands at (0, 1.55, 0) and looks along +z.
#if !defined(GAME_GLSL)||defined(E_studio_fs)          // game.glsl is compiled once for every shader: only the fragment stage has these pictures
#ifdef GAME_GLSL
layout(buffer_reference,scalar,buffer_reference_align=16) restrict readonly buffer StudioR { StudioU s; };
#define SU (StudioR(SB(0)).s)
#define SA
#define SP
#define SF
#define G_(t,p) texelFetch(TEX(t),p,0)
#define Z_(p) texelFetch(TEX(3),p,0).r
#define BG_(uv,l) textureLod(sampler2D(TEX(4),smpC),uv,l).rgb
#else
#define SU S
#define SF static
#define SA constant StudioU&S, texture2d<float> G0, texture2d<float> G1, texture2d<float> G2, depth2d<float> Zt, texture2d<float> Bg,
#define SP S,G0,G1,G2,Zt,Bg,
#define G_(t,p) sgRead(t,p,G0,G1,G2)
SF float4 sgRead(int t,int2 p,texture2d<float> G0,texture2d<float> G1,texture2d<float> G2){ return t==0?G0.read(uint2(p)):t==1?G1.read(uint2(p)):G2.read(uint2(p)); }
#define Z_(p) Zt.read(uint2(p))
#define BG_(uv,l) Bg.sample(smpC,uv,level(l)).rgb
#endif

// where a point of the room is in the photograph
SF float2 sgPhoto(float3 q){ const float z=max(abs(q.z),.5f); return saturate(float2(1.3274f*q.x/z*.5f+.5f,.5f-(.0939f+2.3598f*(q.y-1.55f)/z)*.5f)); }
SF float sgSeg(float2 p,float2 a,float2 b){ const float2 d=b-a; const float t=saturate(dot(p-a,d)/max(dot(d,d),1e-5f)); return length(p-a-d*t); }
SF bool sgRect(float2 uv,float x0,float y0,float x1,float y1){ return uv.x*2688.f>x0&&uv.x*2688.f<x1&&uv.y*1512.f>y0&&uv.y*1512.f<y1; }
// what of the room stands in front of the bike: the cart with the screens, the wheel chock of the lift, the wall around the door
SF bool sgHidden(float2 photo,float3 w){
    if(w.z>7.45f&&(sgRect(photo,775,778,922,855)||sgRect(photo,756,840,962,1062))) return true;
    if(w.z>7.25f&&(sgRect(photo,1556,930,1592,1040)||sgRect(photo,1592,928,1624,1040)||sgRect(photo,1518,990,1648,1044))) return true;
    return w.z>11.9f&&!sgRect(photo,706,625,1110,917);
}
SF float sgGGX(float nh,float a){ const float a2=a*a,d=nh*nh*(a2-1)+1; return a2/(PI*d*d); }
SF float3 sgLamp(float3 to,float3 col,float3 N,float3 V,float3 diff,float3 F0,float a,float nv,float coat){
    const float d2=dot(to,to); const float3 L=to/sqrt(max(d2,1e-4f)); const float nl=saturate(dot(N,L)); if(nl<=0) return float3(0,0,0);
    const float3 H=normalize(L+V); const float nh=saturate(dot(N,H)), fr=pow(1-saturate(dot(V,H)),5.f), k=a*.5f, vis=.25f/((nv*(1-k)+k)*(max(nl,.02f)*(1-k)+k));
    const float3 F=F0+(float3(1,1,1)-F0)*fr; float3 c=diff*(float3(1,1,1)-F)/PI+F*min(sgGGX(nh,a)*vis,40.f); c+=float3(1,1,1)*(coat*(.04f+.96f*fr)*min(sgGGX(nh,.012f)*.25f,60.f));
    return c*col*(nl/(d2+.6f));
}
// one point of the bike in the light of the room, already as the screen shows it
SF float3 sgBike(SA int2 p,float3 w){
    const float4 a4=G_(0,p), n4=G_(1,p), m4=G_(2,p); const float3 alb=a4.rgb*a4.rgb, N=normalize(n4.xyz), V=normalize(SU.eye.xyz-w); const int mood=int(SU.eye.w+.5f);
    if(m4.w>.9f) return film(alb*(.35f+m4.y*5.f));                                  // a lamp that is on
    const float rough=max(n4.w,.06f), metal=m4.x, coat=m4.y, ao=a4.a, nv=max(dot(N,V),.05f), a=rough*rough;
    const float3 F0=mix(float3(.04f,.04f,.04f),alb,metal), diff=alb*(1-metal);
    const float room=mood==2?.16f:1.f, signs=mood==1?0.f:1.f;
    const float3 white=float3(1.f,.93f,.84f);
    float3 c=float3(0,0,0);
    c+=sgLamp(float3(-1.6f,3.5f,3.9f)-w,white*(62.f*room),N,V,diff,F0,a,nv,coat);          // the hanging lamps
    c+=sgLamp(float3(1.9f,3.8f,6.4f)-w,white*(52.f*room),N,V,diff,F0,a,nv,coat);
    c+=sgLamp(float3(.2f,1.9f,1.6f)-w,float3(.72f,.80f,1.f)*(11.f*room),N,V,diff,F0,a,nv,coat);
    c+=sgLamp(float3(-3.6f,2.5f,6.6f)-w,mix(white,float3(.62f,.18f,1.f),signs)*30.f,N,V,diff,F0,a,nv,coat);
    c+=sgLamp(float3(4.4f,2.5f,6.9f)-w,mix(white,float3(.10f,.66f,1.f),signs)*34.f,N,V,diff,F0,a,nv,coat);
    c+=sgLamp(float3(.4f,3.0f,10.5f)-w,mix(white,float3(1.f,.34f,.10f),signs)*40.f,N,V,diff,F0,a,nv,coat);
    c+=sgLamp(float3(.4f,.08f,5.75f)-w,float3(.08f,.70f,1.f)*(1.6f*signs),N,V,diff,F0,a,nv,coat);          // the light strip under the lift
    const float3 under=(SU.rear.xyz+SU.front.xyz)*.5f+float3(0,.16f,0);
    c+=sgLamp(under-w,SU.neon.xyz*(3.2f*SU.neon.w),N,V,diff,F0,a,nv,0.f);
    for(int i=0;i<6;i++){ const float4 g=SU.glow[i]; if(g.w>0) c+=sgLamp(g.xyz-w,SU.glowCol[i].xyz*(g.w*4.f),N,V,diff,F0,a,nv,0.f); }
    // what the paint and the chrome mirror is the room itself; its brightest parts are lamps
    float3 amb=BG_(sgPhoto(w+N*4.f),9.f); c+=diff*(amb*1.9f+float3(.05f,.045f,.065f))*(ao*(mood==2?.4f:1.f));
    const float3 R=reflect(-V,N); float3 e=BG_(sgPhoto(w+R*5.f),rough*9.f); e=e*1.15f+e*e*e*e*5.f; if(mood==1) e=mix(e,float3(1,1,1)*dot(e,float3(.3f,.5f,.2f))*1.5f,.7f); if(mood==2) e*=.55f;
    if(R.y>.55f) e=mix(e,float3(.09f,.07f,.12f),saturate((R.y-.55f)*3.f)*rough);
    const float fr=pow(1-nv,5.f); const float3 F=F0+(max(float3(1-rough,1-rough,1-rough),F0)-F0)*fr;
    c+=e*F*mix(1.f,ao,rough); const float Fc=(.04f+.96f*fr)*coat; c=c*(1-Fc*.6f)+e*Fc*.9f;
    return film(c*1.15f);
}
SF float3 sgWorld(SA float2 ndc,float z){ const float4 h=SU.invViewProj*float4(ndc.x,ndc.y,max(z,1e-6f),1); return h.xyz/h.w; }
// is this point on the deck of the lift? (centre, direction along it and half sizes, from the photograph)
SF bool sgDeck(float2 xz){ const float2 d=xz-float2(.07f,6.45f); return abs(d.x*.817f+d.y*.576f)<1.16f&&abs(-d.x*.576f+d.y*.817f)<.37f; }
SF float3 sgRoom(SA float2 photo,float3 rd){
    const int mood=int(SU.eye.w+.5f);
    float3 c=BG_(photo,0.f); const float l=dot(c,float3(.2126f,.7152f,.0722f));
    if(mood==1) c=mix(c,float3(l,l,l),.45f)*1.45f;
    if(mood==2) c*=mix(.24f,1.f,smoothstep(.16f,.55f,max(c.r,max(c.g,c.b))));
    if(rd.y>=-.02f||SU.front.w<=0) return c;
    // the floor or the deck under this pixel
    float t=(.24f-SU.eye.y)/rd.y; float3 f=SU.eye.xyz+rd*t; bool deck=sgDeck(f.xz);
    if(!deck){ t=-SU.eye.y/rd.y; f=SU.eye.xyz+rd*t; }
    if(t>14.f) return c;
    const float2 ra=SU.rear.xz, fa=SU.front.xz; const float d=sgSeg(f.xz,ra,fa), high=.5f*(SU.rear.y+SU.front.y)-f.y;
    const float near=saturate(1-abs(high)*3.2f)*SU.front.w;
    const float shade=.52f*exp(-d*d/.052f)+.42f*(exp(-dot(f.xz-ra,f.xz-ra)/.016f)+exp(-dot(f.xz-fa,f.xz-fa)/.012f));
    c*=1-saturate(shade)*near;
    const float glow=exp(-d*d/.20f)*saturate(1-abs(high-.1f)*1.6f)*SU.front.w;
    c+=SU.neon.xyz*(glow*SU.neon.w*(c*2.2f+float3(.10f,.10f,.10f)));
    // wet concrete and steel mirror the bike
    const float3 r=float3(rd.x,-rd.y,rd.z); const float jitter=fract(52.98f*fract(dot(photo*float2(2688,1512),float2(.0671f,.00584f))));
    for(int i=0;i<22;i++){
        const float s=(float(i)+jitter)*.085f+.03f; const float3 q=f+r*s+float3(0,.004f,0);
        const float4 h=SU.viewProj*float4(q.x,q.y,q.z,1); if(h.w<.2f) break;
        const float2 uv=float2(h.x/h.w*.5f+.5f,.5f-h.y/h.w*.5f); if(uv.x<=0||uv.x>=1||uv.y<=0||uv.y>=1) break;
        const int2 p=int2(uv*SU.size.xy);
        const float z=Z_(p); if(z<=0) continue;
        const float behind=h.w-.1f/z;
        if(behind>0&&behind<.28f){
            const float3 w=sgWorld(SP float2(uv.x*2-1,1-uv.y*2),z);
            const float k=(deck?.16f:.30f)*saturate(1-s/1.9f);
            c=mix(c,sgBike(SP p,w)*.85f+c*.25f,k);
            break;
        }
    }
    return c;
}
SF float4 sgPixel(SA float2 uv,float2 pixel){
    float3 sum=float3(0,0,0);
    for(int k=0;k<4;k++){
        const float2 o=float2(float(k&1)-.5f,float(k>>1)-.5f)*.5f; const float2 q=uv+o*pixel; const float2 ndc=float2(q.x*2-1,1-q.y*2);
        const float2 photo=ndc*SU.image.xy+SU.image.zw;
        const int2 p=int2(q*SU.size.xy); const float z=Z_(p);
        const float3 far=sgWorld(SP ndc,.01f), rd=normalize(far-SU.eye.xyz);
        float3 c; bool bike=false; float dist=1e6f;
        if(z>0){ const float3 w=sgWorld(SP ndc,z); if(!sgHidden(photo,w)){ c=sgBike(SP p,w); bike=true; dist=length(w-SU.eye.xyz); } }
        if(!bike) c=sgRoom(SP photo,rd);
        for(int i=0;i<6;i++){          // the small lights on the bike shine a little into the air
            const float4 g=SU.glow[i]; if(g.w<=0) continue; const float3 to=g.xyz-SU.eye.xyz; const float along=dot(to,rd), d2=dot(to,to)-along*along;
            c+=SU.glowCol[i].xyz*(exp(-d2/(g.w*g.w*.22f))*(bike&&dist<along-.22f?.12f:.55f));
        }
        sum+=c;
    }
    return float4(sum*.25f,1);
}
#ifdef GAME_GLSL
layout(location=0) in float2 i_uv; layout(location=0) out float4 c0;
void main(){ c0=sgPixel(i_uv,float2(dFdx(i_uv.x),dFdy(i_uv.y))); }
#else
fragment float4 studio_fs(FS v [[stage_in]], constant StudioU&S [[buffer(0)]], texture2d<float> G0 [[texture(0)]], texture2d<float> G1 [[texture(1)]], texture2d<float> G2 [[texture(2)]], depth2d<float> Zt [[texture(3)]], texture2d<float> Bg [[texture(4)]]){
    return sgPixel(SP v.uv,float2(dfdx(v.uv.x),dfdy(v.uv.y)));
}
#endif
#endif
