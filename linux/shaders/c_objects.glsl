// ================= bikes, riders, roadside things
struct Xf { float3 p,q,n; };
Xf posed(VtxU v,Obj o,bool past){
    float3 p=v.p, n=v.n, q=p;
    if(o.skinned!=0){ float4 w=float4(v.wt)/255, a=float4(0),b=float4(0); float3 c=float3(0); for(int i=0;i<4;i++) if(w[i]>0){ float4x4 j=BoneR(SB(3)).v[v.jn[i]]; a+=j*float4(p,1)*w[i]; c+=(j*float4(n,0)).xyz*w[i]; if(past) b+=BoneR(SB(4)).v[v.jn[i]]*float4(p,1)*w[i]; } p=a.xyz/max(a.w,.001f); q=past?b.xyz/max(b.w,.001f):p; n=c; }
    if(o.kind==6&&o.pad==WHEEL_RIG&&v.jn.x==1u){
        float3 pivot=float3(v.uv.x,v.uv.y,0.f);
        float3 delta=p-pivot;
        return Xf((o.model*float4(pivot,1)).xyz+delta,(o.prev*float4(pivot,1)).xyz+delta,n);
    }
    return Xf((mul(o.model,float4(p,1))).xyz,(mul(o.prev,float4(q,1))).xyz,normalize((mul(o.model,float4(n,0))).xyz));
}
float4 vcol(VtxU v,Obj o){ float4 c=(float4(v.col))/255; c.rgb*=c.rgb; if(v.mr.w==200) c.rgb=o.tint.rgb; else if(o.kind==0||o.kind==2) c.rgb*=o.kind==2?o.tint.rgb:(float3(1)); return c; }
// a light across the bay (spark in nicechateaudraw.h): only at night and only from afar
float3 sparkAt(VtxU v,float3 p,float k){ return v.mr.w==255&&v.mr.x==77?p-v.n*(v.uv.x*(1.f-k)):p; }
// the hands of a clock (clockHands in nicemonuments.h): every corner waits at the middle of the dial, uv = across and along the hand, 100 more across for the minute hand
float3 clockHand(float3 p,float3 n,float2 uv,float2 turned){ const bool minute=uv.x>50.f; const float a=minute?turned.y:turned.x, c=cos(a), s=sin(a); uv.x-=minute?100.f:0.f; return p+float3(n.z,0,-n.x)*(uv.x*c+uv.y*s)+float3(0,uv.y*c-uv.x*s,0); }
#ifdef E_mesh_vs
layout(buffer_reference,scalar,buffer_reference_align=16) restrict readonly buffer C1_ { Obj ob_; };
VO mesh_vs(uint id){ const Obj ob=C1_(SB(1)).ob_;
    VtxU v=vtx(VtxR(SB(2)).v[id]); Xf x=posed(v,ob,true); if(v.mr.w==255&&v.mr.x==77) x.p=x.q=sparkAt(v,x.p,smoothstep(300.f,700.f,distance(x.p,FRAME.eye.xyz))*smoothstep(.15f,.5f,FRAME.sunCol.w));
    if(v.mr.w==158&&ob.kind==6) x.p=x.q=clockHand(x.p,x.n,v.uv,FRAME.dial.xy);
    if(v.mr.w==157&&ob.kind==6){ x.p.y-=v.uv.x*(.30f-.30f*sin(FRAME.eye.w*2.2f+v.uv.y)); x.q=x.p; }
    return VO(mul(FRAME.viewProj,float4(x.p,1)),x.p,x.q,x.n,(float3(v.p)),v.uv,vcol(v,ob),(float4(v.mr))/255);
}
layout(location=0) out float3 o_w; layout(location=1) out float3 o_pw; layout(location=2) out float3 o_n; layout(location=3) out float3 o_b; layout(location=4) out float2 o_uv; layout(location=5) out float4 o_col; layout(location=6) out float4 o_mr;
void main(){ VO o=mesh_vs(uint(gl_VertexIndex)); gl_Position=o.pos; o_w=o.w; o_pw=o.pw; o_n=o.n; o_b=o.b; o_uv=o.uv; o_col=o.col; o_mr=o.mr; }
#endif
#ifdef E_mesh_sh
layout(buffer_reference,scalar,buffer_reference_align=16) restrict readonly buffer C0_ { float4x4 m_; };
layout(buffer_reference,scalar,buffer_reference_align=16) restrict readonly buffer C1_ { Obj ob_; };
ShO mesh_sh(uint id){ const float4x4 m=C0_(SB(0)).m_; const Obj ob=C1_(SB(1)).ob_;  VtxU v=vtx(VtxR(SB(2)).v[id]); Xf x=posed(v,ob,false); return ShO(mul(m,float4(sparkAt(v,x.p,0.f),1)),v.uv); }
layout(location=0) out float2 o_uv;
void main(){ ShO o=mesh_sh(uint(gl_VertexIndex)); gl_Position=o.pos; o_uv=o.uv; }
#endif
float3 turn(float3 p,Inst i){ float c=cos(i.rot.x),s=sin(i.rot.x); return float3(p.x*c+p.z*s,p.y,-p.x*s+p.z*c); }
float3 placed(VtxU v,Inst i,Obj ob,float t){ float3 p=turn((float3(v.p))*i.posScale.w,i)+i.posScale.xyz; if(ob.kind==2){ float h=max(0.f,float(v.p.y))*i.posScale.w; p.xz+=float2(.8,.35)*(sin(t*2.1f+i.posScale.x+p.y*1.4f)*.016f+sin(t*5.3f+p.x*3+p.z*2)*.004f)*h; } return p; }
#ifdef E_inst_vs
layout(buffer_reference,scalar,buffer_reference_align=16) restrict readonly buffer C1_ { Obj ob_; };
VO inst_vs(uint id,uint in_){ const Obj ob=C1_(SB(1)).ob_;
    VtxU v=vtx(VtxR(SB(2)).v[id]); Inst i=InstR(SB(3)).v[in_+0]; float3 p=placed(v,i,ob,FRAME.eye.w); float4 c=vcol(v,ob); c.rgb*=(.72f+.56f*i.rot.w)*(ob.kind==0?ob.tint.rgb:(float3(1))); return VO(mul(FRAME.viewProj,float4(p,1)),p,p,normalize(turn((float3(v.n)),i)),(float3(v.p)),v.uv,c,(float4(v.mr))/255);
}
layout(location=0) out float3 o_w; layout(location=1) out float3 o_pw; layout(location=2) out float3 o_n; layout(location=3) out float3 o_b; layout(location=4) out float2 o_uv; layout(location=5) out float4 o_col; layout(location=6) out float4 o_mr;
void main(){ VO o=inst_vs(uint(gl_VertexIndex),uint(gl_InstanceIndex)); gl_Position=o.pos; o_w=o.w; o_pw=o.pw; o_n=o.n; o_b=o.b; o_uv=o.uv; o_col=o.col; o_mr=o.mr; }
#endif
#ifdef E_inst_sh
layout(buffer_reference,scalar,buffer_reference_align=16) restrict readonly buffer C0_ { float4x4 m_; };
layout(buffer_reference,scalar,buffer_reference_align=16) restrict readonly buffer C1_ { Obj ob_; };
layout(buffer_reference,scalar,buffer_reference_align=16) restrict readonly buffer C4_ { float t_; };
ShO inst_sh(uint id,uint in_){ const float4x4 m=C0_(SB(0)).m_; const Obj ob=C1_(SB(1)).ob_; const float t=C4_(SB(4)).t_;  VtxU v=vtx(VtxR(SB(2)).v[id]); return ShO(mul(m,float4(placed(v,InstR(SB(3)).v[in_+0],ob,t),1)),v.uv); }
layout(location=0) out float2 o_uv;
void main(){ ShO o=inst_sh(uint(gl_VertexIndex),uint(gl_InstanceIndex)); gl_Position=o.pos; o_uv=o.uv; }
#endif
#ifdef E_sh_fs
void sh_fs(ShO v){   if(texture(sampler2D(TEX(0),smpR),v.uv,-1.f).a<.35f) discard; }
layout(location=0) in float2 i_uv;
void main(){ ShO v; v.pos=gl_FragCoord; v.uv=i_uv; sh_fs(v); }
#endif

float3 tipped(float3 N,float3 dp1,float3 dp2,float2 d1,float2 d2,float3 n){ float3 q2=cross(dp2,N),q1=cross(N,dp1), T=q2*d1.x+q1*d2.x, Bt=q2*d1.y+q1*d2.y; float im=rsqrt(max(max(dot(T,T),dot(Bt,Bt)),1e-20f)); return normalize(T*im*n.x+Bt*im*n.y+N*n.z); }
float edgeAt(float x,float w,float s){ return smoothstep(w+s,w-s,fabs(x)); }
// one-piece racing suit, painted and stitched by position on the body (centimetres, arms out sideways)
// boots, cuffs, plates and hump: they are parts of their own (kind 20 and up)
void bumpG(inout float h,float aa,float x,float w){ h+=smoothstep(w+aa*.5f,0.f,fabs(x)); }
void gear(float3 p,float3 fw,int kind,Obj ob,float3 mark,float num,inout float3 c,inout float3 N,inout float rough,inout float coat){
    float ax=fabs(p.x), aa=max(fw.x+fw.y+fw.z,.05f), h=0; float3 blk=(float3(.016)), A=ob.tint.rgb, B=ob.tint2.rgb;
    if(kind==20){ c=blk*1.15f; rough=.40f; coat=.10f; float cz=mix(-3.3f,-4.4f,saturate((p.y-9)/14)); bumpG(h,aa,p.y-14.5f,.35f); bumpG(h,aa,p.y-30.5f,.35f); if(p.z<cz-1) bumpG(h,aa,ax-14.3f,.3f); if(p.y>8.5f&&p.y<13.5f&&p.z>1) h+=.8f*smoothstep(.30f,.05f,fabs(fract(p.y/1.25f)-.5f))*smoothstep(.5f,.1f,aa);
        if(p.y>33.0f){ c=B; rough=.5f; } if(p.z>7&&p.y<5.6f&&p.y>.9f&&fabs(ax-17)>3.4f){ c=blk*5; rough=.32f; coat=.3f; } if(p.y>1.0f&&p.y<1.7f){ c=A; } if(p.y<=1.0f){ c=(float3(.028)); rough=.88f; coat=0; h+=.7f*step(.55f,fract(p.z/1.5f))*smoothstep(.6f,.15f,aa); } }
    else if(kind==21){ c=blk*1.2f; rough=.5f; coat=0; float e=ax-58; if(e>1.0f&&e<4.6f) c=A; if(e>4.6f&&e<5.4f) c=B; bumpG(h,aa,e-1.0f,.25f); bumpG(h,aa,e-5.4f,.25f); bumpG(h,aa,e-9.5f,.3f); }
    else if(kind==23){ bool rim=ax>6.3f||p.y>149.5f||p.y<118; c=rim?A:blk*1.6f; rough=.33f; coat=.25f; bumpG(h,aa,max(ax-6.3f,max(p.y-149.5f,118-p.y)),.35f); c=mix(c,mark,num); }
    else if(kind>=25){          // the made gloves of the first-person view (cockpit.h): black leather, its moulded guard, the rider's colour, stitching
        float g0=vnoise(p.x*9+p.z*4,p.y*9+p.z*6), g1=vnoise(p.y*8+p.x*5,p.z*8+p.x*3); N=normalize(N+(float3(g0,g1,vnoise(p.z*9+p.y*2,p.x*9+p.y*4))-.5f)*(kind==25?.16f:.02f));
        if(kind==25){ c=blk*(1.0f+.7f*g0); rough=.40f; coat=.12f; } else if(kind==26){ c=blk*1.3f; rough=.20f; coat=.80f; c*=1+1.2f*step(.5f,fract((p.x+p.z)*3.2f))*step(.5f,fract((p.x-p.z)*3.2f))*smoothstep(.16f,.05f,aa); } else if(kind==27){ c=mark*.52f; rough=.40f; coat=.15f; } else { c=float3(.060f,.062f,.066f); rough=.75f; coat=0; } }
    else { c=kind==24?A:blk*2.6f; rough=.27f; coat=.55f; if(kind==24&&ax<30){ float s=p.y>100?p.z+3:p.y>40?p.y-50.5f:p.y-24.5f, w=p.y>100?1.0f:.9f; c=mix(c,B,smoothstep(w+aa,w-aa,fabs(s))); } }
    c*=1-.72f*saturate(h); rough=mix(rough,.7f,saturate(h)); float gr=vnoise(p.x*7+p.z*5,p.y*7+p.z*3); rough+=.10f*(gr-.5f); c*=.93f+.14f*vnoise(p.x*.35f+p.z*.4f,p.y*.35f);
}
void bumpL(inout float h,float x,float w){ h+=smoothstep(w,0.f,fabs(x)); }
float fold2(float3 z){ return vnoise(z.x+z.z*1.3f,z.y+z.z*.3f)+.42f*vnoise(z.x*2.1f-z.z*2,z.y*2.3f+5); }
void leathers(float3 p,float3 fw,float2 px_,float2 py_,int kind,texture2D T,Obj ob,inout float3 c,inout float3 N,inout float rough,inout float coat){
    // name on the lower back, number on the hump: one row of the picture for every rider
    const float row=ob.pad-1, rows=dimT(T).y/128.f; float3 mark=lum(ob.tint2.rgb)>max(.12f,lum(ob.tint.rgb))?ob.tint2.rgb:lum(ob.tint.rgb)>.05f?ob.tint.rgb:(float3(.62f)); float2 nu=float2((10.4f-p.x)/20.8f,(109.7f-p.y)/6.4f), hu=float2((5.9f-p.x)/11.8f,(145.5f-p.y)/16.5f); float2 cl=saturate(nu), ch=saturate(hu); float2 u0=float2(cl.x*.75f,(row+cl.y)/rows), u1=float2(.8f+ch.x*.2f,(row+ch.y)/rows);
    float name=textureGrad(sampler2D(T,smpT),u0,px_*float2(-.75f/20.8f,-1/(6.4f*rows)),py_*float2(-.75f/20.8f,-1/(6.4f*rows))).r*float(p.z<-2&&row>=0&&nu==cl), num=textureGrad(sampler2D(T,smpT),u1,px_*float2(-.2f/11.8f,-1/(16.5f*rows)),py_*float2(-.2f/11.8f,-1/(16.5f*rows))).r*float(row>=0&&hu==ch);
    if(kind>=20){ gear(p,fw,kind,ob,mark,num,c,N,rough,coat); return; }
    float ax=fabs(p.x); bool arm=ax>20&&p.y>120, glove=ax>69, boot=false; float3 blk=(float3(.014)), A=ob.tint.rgb, B=ob.tint2.rgb; c=blk; rough=.35f; coat=.18f; float aa=max(fw.x+fw.y,.05f), h=0, soft=1;
    if(!arm&&p.y>98){ float v=p.y-128-ax*.55f; c=mix(c,B,edgeAt(v,7.6f,aa)); c=mix(c,A,edgeAt(v,6.2f,aa)); if(p.y>137+ax*.2f) c=mix(c,A,.95f); if(p.z<0&&ax<7.5f&&p.y>118){ c=blk*1.3f; rough=.38f; soft=.2f; } bumpL(h,v-7.6f,.35f); bumpL(h,ax-7.5f,p.z<0?.4f:.01f); bumpL(h,ax,p.z>0?.35f:.01f); if(p.z>0&&ax<.55f){ c=(float3(.35)); rough=.35f; } }
    if(arm){ float b=ax-34; c=mix(c,B,edgeAt(b,5.2f,aa)); c=mix(c,A,edgeAt(b,3.8f,aa)); bumpL(h,b-5.2f,.35f); bumpL(h,b+5.2f,.35f); float el=ax-47; if(p.z<1&&fabs(el)<6){ c=mix(c,blk*2.2f,.9f); rough=.36f; soft=.15f; bumpL(h,fabs(el)-6,.4f); } bumpL(h,ax-61,.4f); }
    if(glove){ c=blk*1.2f; rough=.55f; float k=ax-70.5f; bumpL(h,k,.5f); if(fabs(k)<1.6f) c=A; if(ax>77&&p.y>136){ c=blk*3; rough=.25f; soft=.1f; } }
    if(p.y<98&&!boot){ float sx=edgeAt(p.z+1,2.6f,aa)*step(9.f,ax)*step(56.f,p.y); c=mix(c,A,sx); bumpL(h,fabs(p.z+1)-2.6f,.3f*step(9.f,ax)); float2 kq=float2(p.y-50,(ax-9.5f)*1.3f); float kn=length(kq)-7.5f; if(p.z>1){ if(kn<0){ c=blk*1.8f; rough=.34f; soft=.15f; } bumpL(h,kn,.45f); } bumpL(h,p.y-97,.5f); if(p.y>78&&p.z<-3){ c=blk*.9f; rough=.62f; } }
    if(boot){ c=blk*.9f; rough=.30f; coat=.15f; bumpL(h,p.y-26,.6f); bumpL(h,p.y-17,.35f); if(p.y>9&&p.y<23&&p.z>2) { c=A; } if(p.y<2.2f){ c=blk*.6f; rough=.8f; coat=0; } }
    if(!arm&&p.z<0&&p.y>84&&p.y<100&&p.y>86) h+=.55f*smoothstep(.32f,.05f,fabs(fract(p.y/1.3f)-.5f))*smoothstep(.55f,.12f,aa)*step(ax,11.f);          // the stretch panel above the seat
    c=mix(c,mark,name); if(name>.5f) rough=.42f;
    // wrinkles where leather folds: finer round elbows, knees and waist
    float fold=arm?smoothstep(14.f,2.f,fabs(ax-47))+.35f:smoothstep(16.f,3.f,fabs(p.y-54))+smoothstep(14.f,2.f,fabs(p.y-101))*.9f+.30f; float e=.45f; float3 q=arm?p.yxz*float3(.20f,.42f,.20f):p*float3(.20f,.42f,.20f);
    float w0=fold2(q); float3 g=float3(fold2(q+float3(e,0,0))-w0,fold2(q+float3(0,e,0))-w0,fold2(q+float3(0,0,e))-w0)/e; if(arm) g=g.yxz; N=normalize(N-.115f*fold*soft*g);
    c*=1-.75f*saturate(h); rough=mix(rough,.68f,saturate(h)); float gr=vnoise(p.x*11+p.z*7,p.y*11+p.z*5); rough=clamp(rough+.10f*(gr-.5f),.14f,.85f); coat*=1.f-.65f*saturate(h); c*=.93f+.14f*vnoise(p.x*.35f+p.z*.2f,p.y*.35f);
}
// weather leaves its marks on everything that stands outside: blotches, rain streaks down walls, dirt near the ground, lines of the wooden forms on concrete
void worn(float3 w,float3 fw,float3 n0,float metal,inout float3 c,inout float3 N,inout float rough){
    float3 a=fabs(n0); bool flat_=a.y>.7f; float2 p=flat_?w.xz:a.x>a.z?float2(w.z,w.y):float2(w.x,w.y); float px=max(flat_?fw.x+fw.z:a.x>a.z?fw.z+fw.y:fw.x+fw.y,1e-4f), k=(1-metal*.75f)*smoothstep(.12f,.55f,rough);
    float big=vnoise(p.x*.33f+17,p.y*.21f)*.6f+vnoise(p.x*.9f+3,p.y*.7f)*.4f, mid=vnoise(p.x*3.1f+9,p.y*2.3f), run=flat_?.5f:vnoise(p.x*4.6f,p.y*.22f+7)*.65f+vnoise(p.x*13.f,p.y*.5f)*.35f, fine=mix(.5f,vnoise(p.x*61,p.y*57),smoothstep(.009f,.003f,px)); float t=.62f*(big-.5f)+.28f*(mid-.5f)+.62f*(run-.5f)*(flat_?0:1)+.20f*(fine-.5f);
    c*=1+k*t*1.15f; c=mix(c,c*float3(.80f,.70f,.56f),k*smoothstep(.60f,.86f,run)*.55f); rough=clamp(rough+k*(mid-.5f)*.22f,.05f,1.f);
    if(rough>.72f&&!flat_&&lum(c)>.14f){ float2 f=fabs(fract(float2(p.x/4.8f,p.y/1.22f))-.5f)*float2(4.8f,1.22f); float d=min(2.4f-f.x,.61f-f.y); c*=1-.34f*k*smoothstep(.022f+px,.004f,d)*smoothstep(.09f,.02f,px); }
    if(px<.02f&&rough>.5f){ float e=.012f; float3 t1=normalize(cross(n0,a.y<.9f?float3(0,1,0):float3(1,0,0))),t2=cross(n0,t1); float h0=vnoise(p.x*34,p.y*34),h1=vnoise((p.x+e)*34,p.y*34),h2=vnoise(p.x*34,(p.y+e)*34); N=normalize(N-(t1*(h1-h0)+t2*(h2-h0))*.28f*k*smoothstep(.02f,.004f,px)); }
}
float3 accentRgb(int idx){
    const float3 A[8]=float3[8](float3(.92f,.94f,.98f),float3(.04f,.88f,1.f),float3(.98f,.74f,.10f),float3(.95f,.08f,.06f),float3(.98f,.12f,.64f),float3(.20f,.98f,.18f),float3(1.f,.46f,.04f),float3(.04f,.05f,.07f));
    return A[idx&7];
}
const int POLICE_FONT[42]=int[42](30,17,17,30,16,16,16,14,17,17,17,17,17,14,16,16,16,16,16,16,31,14,4,4,4,4,4,14,14,17,16,16,16,17,14,31,16,16,30,16,16,31);
// the police of the French town, on a white car: a blue band with POLICE on its sides and back, a red line under it. p in metres: x across, y up, z forwards
bool policeWord(float u,float v){ if(u<0.f||u>=35.f||v<0.f||v>=7.f) return false; int cell=int(u), col=cell%6; return col<5&&((POLICE_FONT[(cell/6)*7+int(v)]>>(4-col))&1)!=0; }
void policeLivery(float3 p,inout float3 c,inout float coat){
    float3 white=float3(.74f,.75f,.76f), blue=float3(.010f,.045f,.36f), red=float3(.52f,.012f,.008f);
    bool side=abs(p.x)>.55f&&p.z>-1.95f&&p.z<1.75f, back=p.z<-1.6f&&abs(p.x)<.80f;
    coat=max(coat,.6f);
    if(side){ if(p.y>.58f&&p.y<.625f) c=red; if(p.y>.65f&&p.y<.98f){ c=blue; if(policeWord(((p.x>0.f?p.z:-p.z)+.70f)*25.f,(.935f-p.y)*29.f)) c=white; } }
    else if(back){ if(p.y>.84f&&p.y<1.08f){ c=blue; if(policeWord((p.x+.52f)*33.65f,(1.045f-p.y)*40.f)) c=white; } }
}
void bikeCustom(float3 p,float3 N,float3 V,int pad,bool painted,inout float3 c,inout float metal,inout float rough,inout float coat,inout float type){
    const int fin=pad&7, vin=(pad>>3)&7, vcol=(pad>>6)&7, rcol=(pad>>9)&7;
    const bool isWheel=((pad>>12)&1)!=0, rimNeon=((pad>>13)&1)!=0;
    if(painted){
        const float3 ac=accentRgb(vcol);
        if(vin==1){
            float d=fabs(fabs(p.x)-.048f);
            float m=smoothstep(.024f,.016f,d);
            c=mix(c,ac,m*.92f);
        } else if(vin==2){
            float wave=sin(p.y*15.f+p.x*11.f)*.12f+sin(p.y*31.f)*.045f+(vnoise(p.z*8.f,p.y*8.f)-.5f)*.14f;
            float fl=smoothstep(.16f,-.04f,p.z+wave-.15f)*smoothstep(-.38f,.02f,p.z+wave+.25f);
            c=mix(c,ac,fl*.88f);
        } else if(vin==3){
            float ax=fabs(p.x);
            float s1=fabs(fract(p.z*2.6f+p.y*1.9f+ax*3.2f)-.5f);
            float s2=fabs(fract(p.z*2.6f-p.y*2.4f-ax*2.0f)-.5f);
            float tr=max(smoothstep(.10f,.04f,s1),smoothstep(.09f,.035f,s2))*smoothstep(.04f,.12f,ax+fabs(p.z)*.3f);
            c=mix(c,ac,tr*.86f);
        } else if(vin==4){
            float2 g=floor(float2(p.z*11.f,p.y*11.f+fabs(p.x)*6.f));
            float chk=mod(fabs(g.x+g.y),2.f);
            float zone=smoothstep(-.05f,.18f,p.z+.25f)*smoothstep(.75f,.30f,p.z);
            c=mix(c,mix(float3(.02f),ac,chk),zone*.78f);
        } else if(vin==5){
            float u=p.z*58.f+p.x*58.f, wv=p.y*58.f-p.x*58.f;
            float pat=.5f+.5f*sin(u)*sin(wv);
            c=mix(float3(.025f,.028f,.034f),float3(.11f,.12f,.14f),pat);
            metal=.35f; rough=.20f; coat=1.f;
        }
        if(fin==0){ rough=min(rough,.16f); coat=max(coat,.90f); }
        else if(fin==1){ metal=.04f; rough=.66f; coat=.05f; }
        else if(fin==2){ float nv=saturate(dot(N,V)); metal=.84f; rough=mix(.10f,.16f,nv); coat=1.f; c*=mix(1.06f,.96f,nv); }
        else if(fin==3){ float nv=saturate(dot(N,V)); float fr=pow(1.f-nv,1.75f); float3 shift2=mix(ac,float3(.08f,.86f,.98f),.45f); c=mix(c,mix(ac,shift2,smoothstep(.35f,.90f,fr)),fr*.86f); metal=.68f; rough=.11f; coat=1.f; }
        else if(fin==4){ c=mix(c,float3(.86f,.88f,.92f),.54f); metal=.96f; rough=.065f; coat=1.f; }
    } else if(isWheel){
        float rad=length(p.yz);
        if(rcol>0&&rad>.10f&&rad<.245f&&rough<.68f){
            c=mix(c,accentRgb(rcol),.82f); metal=.86f; rough=.18f; coat=.65f;
        }
        if(rimNeon&&rad>.185f&&rad<.228f){
            c=accentRgb(rcol>0?rcol:1); type=1; coat=.95f;
        }
    }
}
#ifdef E_mesh_fs
layout(buffer_reference,scalar,buffer_reference_align=16) restrict readonly buffer C1_ { Obj ob_; };
GB mesh_fs(VO v){ const Obj ob=C1_(SB(1)).ob_;
    if(LEAFY&&ob.tint2.w>0&&ign(v.pos.xy,FRAME.jitter.z)<ob.tint2.w) discard;          // a rider who is almost inside the camera turns transparent
    float3 V=normalize(FRAME.eye.xyz-v.w), N=normalize(v.n); if(dot(N,V)<-.15f) N=-N; float3 c=v.col.rgb; float metal=v.mr.x, rough=v.mr.y, coat=v.mr.z, ao=1, trans=0, type=0, lb=FRAME.roadc.w;
    const float2 ux=dfdx(v.uv),uy=dfdy(v.uv); const float3 wx=dfdx(v.w),wy=dfdy(v.w),bw=fwidth(v.b); const float2 bx=dfdx(v.b.xy),by=dfdy(v.b.xy); const float lk=exp2(lb), lk2=exp2(lb-.7f);
    const bool lens=(ob.tex&8)!=0&&v.mr.w>.99f, own=ob.kind==0&&v.mr.w>.77f&&!lens;          // painted panels and lamps do not look at the picture the rest of the bike wears
    if((ob.tex&1)!=0&&!own){ float4 s=textureGrad(sampler2D(TEX(0),smpR),v.uv,ux*(ob.kind==2?lk2:lk),uy*(ob.kind==2?lk2:lk)); if(ob.kind==2){ trans=.6f; } if(LEAFY&&s.a<(ob.kind==2?.35f:.5f)) discard; c*=s.rgb; }
    if((ob.tex&4)!=0&&!own){ float3 m=textureGrad(sampler2D(TEX(2),smpR),v.uv,ux*lk,uy*lk).rgb; ao=ob.kind==3||(ob.tex&8)!=0?1:m.r; rough=m.g; metal=m.b; }
    if((ob.tex&2)!=0&&!own) N=tipped(N,wx,wy,ux,uy,textureGrad(sampler2D(TEX(1),smpR),v.uv,ux*lk,uy*lk).rgb*2-1);
    if(ob.kind==1) leathers(v.b,bw,bx,by,int(v.mr.w*255+.5f),TEX(0),ob,c,N,rough,coat);
    if(ob.kind==1&&v.mr.w*255.f<19.5f) trans=.14f;          // thin leather and cloth: a little light comes through the edges
    if(ob.kind==6&&v.mr.w<.5f) worn(v.w,abs(wx)+abs(wy),normalize(v.n),metal,c,N,rough);
    if(ob.kind==6&&v.mr.w<.5f){ const int leaf=int(v.mr.y*255.f+.5f); if(leaf==206||leaf==216||(leaf==210&&c.g>c.r&&c.g>c.b*1.3f)) trans=.7f; else if(leaf==200) trans=.45f; }          // fronds and leaves, cloth of awnings and parasols
    // Riviera stone setts (150) and timber (151). World-space joints stay
    // continuous between city blocks. Fade subpixel grooves before filtering.
    int surfaceTag=int(v.mr.w*255.f+.5f);
    if(ob.kind==6 && surfaceTag==150 && N.y>.8f){
        float2 uv=v.w.xz*float2(1.25f,2.5f);
        float px=max(max(abs(wx.x)+abs(wy.x),abs(wx.z)+abs(wy.z)),.0001f);
        uv.x+=.5f*floor(uv.y);
        float2 tile=floor(uv), q=fract(uv)-.5f;
        float2 edge=(.5f-abs(q))*float2(.8f,.4f);
        float d=min(edge.x,edge.y), fade=1.f-smoothstep(.04f,.22f,px);
        float joint=(1.f-smoothstep(.002f,.009f+px*.6f,d))*fade;
        float grain=vnoise(v.w.x*6.f,v.w.z*6.f);
        float variation=vnoise(tile.x*3.f,tile.y*3.f)-.5f;
        float wet=FRAME.look.x*smoothstep(.14f,.77f,grain+.25f*variation);
        c*=1.f+.26f*variation*fade+.14f*(grain-.5f)-.36f*joint-.29f*wet;
        rough=mix(.72f,.24f,wet)+.08f*joint;
        float2 bevel=edge.x<edge.y?float2(q.x,0):float2(0,q.y);
        N=normalize(N+float3(bevel.x,0,bevel.y)*joint*.48f);
    }
    if(ob.kind==6 && (surfaceTag==152 || surfaceTag==153)){
        float py=abs(wx.y)+abs(wy.y);
        if(surfaceTag==152){
            float fade=1.f-smoothstep(.017f,.068f,py);
            float slat=fract(v.w.y*12.f);
            c*=.93f+fade*(.17f-.49f*smoothstep(.63f,.99f,slat));
            N=normalize(N+float3(0,fade*(.21f-.49f*slat),0));
        }else{
            float fade=1.f-smoothstep(.04f,.16f,py);
            float ridges=fract(v.w.y*5.7f+.19f*vnoise(v.w.x*7.f,v.w.z*7.f));
            float fibre=vnoise(v.w.x*36.f+v.w.z*28.f,v.w.y*3.f);
            c*=.85f+fade*(.52f*(fibre-.36f)-.48f*smoothstep(.62f,.98f,ridges));
            N=normalize(N+float3(0,fade*(ridges-.5f)*.7f,0));
        }
    }
    if(ob.kind==6 && surfaceTag==156){                      // a wall of rough stones in pale mortar: every stone its own size, shade and bulge
        float3 n0=normalize(v.n); float2 side=fabs(n0.y)>.7f?float2(1,0):normalize(float2(-n0.z,n0.x)+.0001f); float2 q=fabs(n0.y)>.7f?v.w.xz:float2(dot(v.w.xz,side),v.w.y); q*=float2(2.1f,3.3f);
        float2 cell=floor(q), from=float2(0); float d1=9.f, d2=9.f, own_=0.f;
        for(int j=-1;j<=1;j++) for(int i=-1;i<=1;i++){ float2 k=cell+float2(i,j); float a=fract(sin(dot(k,float2(127.1f,311.7f)))*4375.85f), b=fract(sin(dot(k,float2(269.5f,183.3f)))*4375.85f); float2 to=k+float2(.15f+.7f*a,.15f+.7f*b)-q; float d=max(fabs(to.x),fabs(to.y))*.6f+length(to)*.5f; if(d<d1){ d2=d1; d1=d; from=to; own_=a*.6f+b*.4f; } else d2=min(d2,d); }
        float px=max(fwidth(q.x),fwidth(q.y)), fade=1.f-smoothstep(.22f,.9f,px), joint=(1.f-smoothstep(.02f,.10f+px*.8f,d2-d1))*fade, grain=vnoise(q.x*6.f,q.y*6.f), stain=vnoise(v.w.x*.35f+v.w.z*.4f,v.w.y*.5f+v.w.x*.1f);
        c*=(1.f+fade*(.62f*(own_-.5f)+.26f*(grain-.5f)))*(.80f+.36f*stain); c=mix(c,c*.50f,joint); rough=.88f;
        N=normalize(N-fade*(float3(side.x,0,side.y)*from.x*.55f+float3(0,from.y*.55f,0)));
    }
    if(ob.kind==6 && surfaceTag==151){
        float u=abs(N.x)>abs(N.z)?v.w.z:v.w.x;
        float grain=vnoise(1.8f*u,42.f*v.w.y+vnoise(u,v.w.y)*4.f);
        c*=.77f+.46f*grain;
        rough=.54f+grain*.19f;
    }
    if(ob.kind==3){
        float l=lum(c);
        bool isVisor=(l<.045f&&rough<.35f)||(v.b.z>3.8f&&v.b.y>154.f&&v.b.y<168.f&&l<.12f);
        if(isVisor){
            float fr=pow(1.f-saturate(dot(N,V)),2.0f);
            c=mix(float3(.03f,.05f,.11f),mix(float3(.14f,.72f,1.f),float3(.68f,.22f,.95f),smoothstep(.25f,.85f,fr)),.32f+.58f*fr);
            metal=.88f; rough=.05f; coat=1.f;
        } else {
            rough=min(rough,.18f); coat=max(coat,.92f);
        }
    }
    if(ob.kind==0&&ob.pad!=0&&v.mr.w<.99f) bikeCustom(v.b,N,V,ob.pad,own,c,metal,rough,coat,type);
    if((ob.tex&16)!=0&&own) policeLivery(v.b,c,coat);
    if(lens){ const float red=smoothstep(1.6f,3.f,c.r/max(c.g,.01f)); const bool rear=v.mr.z<.17f; if(rear&&(ob.tex&1)==0) c=float3(.45f,.012f,.010f); const float on=rear?((ob.tex&1)!=0?red:1.f)*(.10f*ob.tint2.y+.55f*ob.tint2.x):.30f*ob.tint2.y; metal=0; rough=.05f; coat=1; ao=1; if(on>.02f){ type=1; coat=on; if(rear) c=max(c,float3(.30f,.010f,.008f))*float3(1,.25f,.25f); else c=max(c,.35f*(float3(1))); } if((ob.tint2.z>1.5f&&abs(v.b.x)>.18f)||(ob.tint2.z<-.5f&&v.b.x<-.18f)||(ob.tint2.z>.5f&&ob.tint2.z<=1.5f&&v.b.x>.18f)){ type=1; coat=max(coat,.92f); c=float3(1.f,.52f,.04f); } }          // the lamp of a car: glass, which only glows when it is switched on
    else if(v.mr.w>.99f&&(ob.kind==0||(ob.kind==6&&FRAME.sunCol.w>.05f))){ type=1; coat=v.mr.z*(ob.kind==0?1-.93f*ob.tint2.y:smoothstep(.05f,.85f,FRAME.sunCol.w)); if(c.r>c.g*6){ float st=smoothstep(.25f,.5f,fabs(fract(v.b.y*70)-.5f)*2); coat*=(.35f+1.5f*ob.tint2.x)*(.45f+.55f*st); } }                          // a lamp: its brightness travels in the coat channel
    if(ob.kind==6&&v.mr.w>.8f&&v.mr.w<.93f){
        int key=int(v.mr.w*255.f+.5f)-SIGNAL_TAG;
        if(key>=0&&key<24){
            bool lit=trafficLens(FRAME.fill.w,key/3)==key%3;
            type=lit?1.f:0.f;
            coat=lit?mix(.80f,.26f,FRAME.sunCol.w):.08f;
            if(!lit) c*=.028f;
        }
    }
    if(ob.kind==6&&int(v.mr.w*255.f+.5f)==MEET_LED){
        type=1.f;
        coat=.12f+.78f*smoothstep(-.25f,1.f,cos(v.w.x*1.15f-FRAME.eye.w*3.f));
    }
    // Nice landmarks: window glass that lights up after dusk (154) and floodlit stone (155).
    if(ob.kind==6 && surfaceTag==161){          // roofs of clay tiles: rows down the slope near by, and from afar old and new patches, lichen and dust
        float2 down=length(N.xz)>.02f?normalize(N.xz):float2(.8f,.6f), q=float2(dot(v.w.xz,float2(-down.y,down.x)),dot(v.w.xz,down)); float px=max(fwidth(q.x),fwidth(q.y)), near_=1.f-smoothstep(.05f,.16f,px);
        float old=vnoise(q.x*.31f,q.y*.19f), spot=vnoise(q.x*1.7f+5.f,q.y*1.1f), lichen=smoothstep(.55f,.80f,vnoise(v.w.x*.13f,v.w.z*.13f)*.6f+spot*.4f);
        c*=(.74f+.42f*old+.20f*(spot-.5f)); c=mix(c,float3(lum(c))*float3(1.02f,.99f,.86f),.34f*lichen); c=mix(float3(lum(c)),c,.84f)*.94f;
        float tile=h01(int(floor(q.x/.24f)),int(floor(q.y/.38f))); c*=mix(1.f,(.80f+.36f*tile)*(.62f+.38f*smoothstep(.02f,.16f,fract(q.y/.38f))),near_);
        float3 side=float3(-down.y,0,down.x); N=normalize(N+side*(cos(q.x/.24f*6.2831853f)*.42f*near_)); rough=.86f;
    }
    if(ob.kind==6 && surfaceTag==154){
        if(FRAME.sunCol.w>.25f){ type=1.f; coat=v.mr.z*smoothstep(.25f,.9f,FRAME.sunCol.w); }
        else { c=c*.07f+float3(.016f,.024f,.036f); rough=.07f; metal=.25f; }
    }
    // the Coulee verte jets and the lit letters (157), the faces of the clocks (159): plain by day, their own colour glows after dusk
    if(ob.kind==6 && (surfaceTag==157 || surfaceTag==159) && FRAME.sunCol.w>.25f){ type=1.f; coat=v.mr.z*smoothstep(.25f,.9f,FRAME.sunCol.w); }
    if(ob.kind==6 && surfaceTag==155){
        worn(v.w,abs(wx)+abs(wy),normalize(v.n),metal,c,N,rough);
        if(FRAME.sunCol.w>.55f){ type=1.f; coat=.20f*v.mr.z*smoothstep(.55f,.95f,FRAME.sunCol.w);
            c*=(.46f+.54f*fabs(.80f*N.x-.60f*N.z))*(.30f+.55f*exp(-max(v.uv.y,0.f)/10.f))*float3(1.f,.80f,.56f); }          // warm floodlights from the foot, soft enough to keep the relief
    }
    // very small shiny details would sparkle: soften them when they are smaller than a pixel
    float3 dn=fwidth(N); rough=sqrt(saturate(rough*rough+min(dot(dn,dn)*.25f,.12f)));
    if(FRAME.art.x==1) c=ob.kind==1||ob.kind==3||((ob.tex&8)==0&&ob.tint2.z>.5f)?float3(1,.09f,0):(float3(0));
    return GB(float4(sqrt(saturate(c)),ao),float4(N,clamp(rough,.045f,1.f)),float4(metal,coat,trans,type),motion(v.w,v.pw));
}
layout(location=0) in float3 i_w; layout(location=1) in float3 i_pw; layout(location=2) in float3 i_n; layout(location=3) in float3 i_b; layout(location=4) in float2 i_uv; layout(location=5) in float4 i_col; layout(location=6) in float4 i_mr; layout(location=0) out float4 c0; layout(location=1) out float4 c1; layout(location=2) out float4 c2; layout(location=3) out float2 c3; layout(location=4) out float4 c4;
void main(){ VO v; v.pos=gl_FragCoord; v.w=i_w; v.pw=i_pw; v.n=i_n; v.b=i_b; v.uv=i_uv; v.col=i_col; v.mr=i_mr; GB r=mesh_fs(v); c0=r.albedo; c1=r.normal; c2=r.mat; c3=r.vel; c4=float4(0); }
#endif

// ================= smoke, dust, sparks and the glow round lamps; drawn after the lighting
struct SO { float4 pos; float2 q; float4 col; float4 misc; float depth; };
#ifdef E_sprite_vs
SO sprite_vs(uint id,uint in_){
    Sprite s=SpriteR(SB(1)).v[in_]; float2 q=float2((0x32>>id)&1,(0x2C>>id)&1)*2-1; float3 c=s.pos.xyz; float cs=cos(s.misc.x),sn=sin(s.misc.x); float2 r=float2(q.x*cs-q.y*sn,q.x*sn+q.y*cs)*s.pos.w*float2(1,1); if(s.misc.y>1.5f){ r=float2(q.x*s.misc.z,q.y); r=float2(r.x*cs-r.y*sn,r.x*sn+r.y*cs)*s.pos.w; }
    float3 w=c+FRAME.right.xyz*r.x+FRAME.up.xyz*r.y; if(s.misc.y>2.5f){ float3 N=s.col.xyz, d=float3(sn,0,cs), T=normalize(d-N*dot(d,N)); w=c+(T*q.y*s.misc.z+cross(N,T)*q.x)*s.pos.w+N*.008f; }          // kind 3 lies flat on the road
    return SO(mul(FRAME.viewProj,float4(w,1)),q,s.col,s.misc,dot(w-FRAME.eye.xyz,FRAME.fwd.xyz));
}
layout(location=0) out float2 o_q; layout(location=1) out float4 o_col; layout(location=2) out float4 o_misc; layout(location=3) out float o_depth;
void main(){ SO o=sprite_vs(uint(gl_VertexIndex),uint(gl_InstanceIndex)); gl_Position=o.pos; o_q=o.q; o_col=o.col; o_misc=o.misc; o_depth=o.depth; }
#endif
#ifdef E_sprite_fs
float4 sprite_fs(SO v){
    float r=length(v.q);
    float zz=texelFetch(TEX(0),ivec2((uint2(v.pos.xy))),0).r, dz=.1f/max(zz,1e-6f)-v.depth;
    if(v.misc.y>2.5f){ if(r>1) discard; float k=1-r*r; return float4(0,0,0,k*sqrt(k)*v.col.a*smoothstep(-.050f,-.012f,dz)*smoothstep(.30f,.10f,dz)); }          // where a tyre presses on the road hardly any light gets in
    if(v.misc.y>1.5f){
        if(v.misc.w>19.5f){          // burning gas: a soft ball whose edge is torn by two layers of noise running through it
            float n=texture(sampler2D(TEX(1),smpR),v.q*.17f+float2(v.misc.w*.37f-FRAME.eye.w*1.9f,v.misc.w*.71f)).r*.62f+texture(sampler2D(TEX(1),smpR),v.q.yx*.43f+float2(v.misc.w*.53f,v.misc.w*.29f-FRAME.eye.w*3.1f)).g*.38f, g=smoothstep(1.f,.15f,r+(n-.42f)*1.55f*(.35f+r))*smoothstep(1.f,.82f,r);
            return float4(v.col.rgb*(g*(.35f+.9f*g))*smoothstep(-.05f,.07f,dz),0);
        }
        if(v.misc.w>1.5f){
            float u=saturate(v.q.x*.5f+.5f);
            float halfW=mix(.82f,.06f,pow(u,.68f));
            float ay=fabs(v.q.y)/max(halfW,1e-3f);
            if(ay>1.f) discard;
            float n=texture(sampler2D(TEX(1),smpR),float2(u*1.4f-FRAME.eye.w*9.f,v.q.y*.65f+v.misc.w)).r;
            float core=pow(saturate(1.f-ay),2.2f)*smoothstep(1.f,.10f,u)*smoothstep(0.f,.08f,u);
            float mach=.82f+.18f*sin(u*20.f-FRAME.eye.w*48.f+v.misc.w*6.f);
            float g=core*(.78f+.38f*n)*mach;
            return float4(v.col.rgb*g*v.col.a*smoothstep(-.02f,.05f,dz),0);
        }
        if(r>1) discard;
        return float4(v.col.rgb*smoothstep(1.f,.0f,r)*v.col.a*step(0.f,dz),0);
    }
    if(r>1) discard;
    if(v.misc.y>.5f){ float g=pow(1-r,3.8f); return float4(v.col.rgb*g*v.col.a*smoothstep(-.04f,.14f,dz),0); }
    float n=texture(sampler2D(TEX(1),smpR),v.q*.21f+v.misc.w).r*.62f+texture(sampler2D(TEX(1),smpR),v.q*.55f+v.misc.w*1.7f).g*.38f, a=smoothstep(1.f,.25f,r+(n-.5f)*1.15f)*v.col.a*saturate(dz/.7f); return float4(v.col.rgb*(.72f+.56f*n)*a,a);
}
layout(location=0) in float2 i_q; layout(location=1) in float4 i_col; layout(location=2) in float4 i_misc; layout(location=3) in float i_depth; layout(location=0) out float4 c0;
void main(){ SO v; v.pos=gl_FragCoord; v.q=i_q; v.col=i_col; v.misc=i_misc; v.depth=i_depth; c0=sprite_fs(v); }
#endif

// ================= overhead wires: ribbons that face the camera. One thinner than a pixel is drawn a pixel wide and lets the sky through
struct WireO { float4 pos; float3 w; float side; float half_; float px; float r; float d; float depth; };
struct WireP { float4 c; float2 vel; };
#ifdef E_wire_vs
WireO wire_vs(uint id){
    VtxU v=vtx(VtxR(SB(2)).v[id]); float3 p=(float3(v.p)), e=p-FRAME.eye.xyz; float d=length(e), r=float(v.jn.x)*.001f, px=d*1.25f*FRAME.inres.w, h=r+px, s=v.uv.x*2-1; p+=normalize(cross((float3(v.n)),e))*(s*h);
    return WireO(mul(FRAME.viewProj,float4(p,1)),p,s,h,px,r,d,dot(p-FRAME.eye.xyz,FRAME.fwd.xyz));
}
layout(location=0) out float3 o_w; layout(location=1) out float o_side; layout(location=2) out float o_half_; layout(location=3) out float o_px; layout(location=4) out float o_r; layout(location=5) out float o_d; layout(location=6) out float o_depth;
void main(){ WireO o=wire_vs(uint(gl_VertexIndex)); gl_Position=o.pos; o_w=o.w; o_side=o.side; o_half_=o.half_; o_px=o.px; o_r=o.r; o_d=o.d; o_depth=o.depth; }
#endif
#ifdef E_wire_fs
WireP wire_fs(WireO v){
    float z=texelFetch(TEX(0),ivec2((uint2(v.pos.xy))),0).r; if(z>0&&.1f/z<v.depth) discard; float a=saturate(v.half_*(1-fabs(v.side))/v.px)*min(1.f,3.4f*v.r/v.px)*.92f*smoothstep(420.f,120.f,v.d); if(a<.004f) discard; return WireP(float4(0,0,0,a),motion(v.w,v.w));
}
layout(location=0) in float3 i_w; layout(location=1) in float i_side; layout(location=2) in float i_half_; layout(location=3) in float i_px; layout(location=4) in float i_r; layout(location=5) in float i_d; layout(location=6) in float i_depth; layout(location=0) out float4 c0; layout(location=1) out float2 c1;
void main(){ WireO v; v.pos=gl_FragCoord; v.w=i_w; v.side=i_side; v.half_=i_half_; v.px=i_px; v.r=i_r; v.d=i_d; v.depth=i_depth; WireP r=wire_fs(v); c0=r.c; c1=r.vel; }
#endif

// ================= rain: seven thousand drops in a box that travels with the camera, each a thin line, lit by the lamps around it
struct RainO { float4 pos; float2 q; float3 c; float depth; };
struct LampCell { uint id2[8]; };
READS(CellR,LampCell);
uint lampId(LampCell c,int i){ i=min(i,15); return (c.id2[i>>1]>>((i&1)*16))&65535u; }
#ifdef E_rain_vs
layout(buffer_reference,scalar,buffer_reference_align=16) restrict readonly buffer C1_ { float4 cam_; };
RainO rain_vs(uint id,uint in_){ const float4 cam=C1_(SB(1)).cam_;
    int k=int(in_); float near_=k%3==0?.42f:1, h4=h01(k,4); float3 B=float3(30,16,30)*near_, h=float3(h01(k,1),h01(k,2),h01(k,3)), v=float3(1.5f,-8.8f,.7f)*(.82f+.36f*h4), c=FRAME.eye.xyz+FRAME.fwd.xyz*B.z*.40f, p=h*B+v*fmod(FRAME.eye.w,600.f); p=c+(fract((p-c)/B)-.5f)*B; float3 rel=v-cam.xyz, dl=rel*.0105f; float d=distance(p,FRAME.eye.xyz), w=max(.0022f,d*.00052f); float2 q=float2((0x32>>id)&1,(0x2C>>id)&1)*2-1; float3 sd=normalize(cross(dl,p-FRAME.eye.xyz)), x=p+dl*(q.y*.5f)+sd*(q.x*w);
    float3 L=float3(.030f,.033f,.042f); int2 cl=(int2((p.xz-FRAME.map.xy)/16)); if(allAboveEq(cl,0)&&allBelow(cl,512)){ LampCell z=CellR(SB(3)).v[cl.y*512+cl.x]; for(int i=0;i<16&&lampId(z,i)!=65535;i++){ Light l=LightR(SB(2)).v[lampId(z,i)]; float3 e=l.posR.xyz-p; float r2=dot(e,e),R2=l.posR.w*l.posR.w; if(r2<R2){ float a=1-r2/R2; L+=l.col.rgb*(a*a/(r2+1.5f)*.050f); } } }
    float fade=smoothstep(.35f,1.3f,d)*cam.w*min(1.f,.0045f/w*.5f+.25f)*(cl.x>=0?1.f:0.f); return RainO(mul(FRAME.viewProj,float4(x,1)),q,min(L,(float3(3)))*fade*(.5f+.7f*h4),dot(x-FRAME.eye.xyz,FRAME.fwd.xyz));
}
layout(location=0) out float2 o_q; layout(location=1) out float3 o_c; layout(location=2) out float o_depth;
void main(){ RainO o=rain_vs(uint(gl_VertexIndex),uint(gl_InstanceIndex)); gl_Position=o.pos; o_q=o.q; o_c=o.c; o_depth=o.depth; }
#endif
#ifdef E_rain_fs
float4 rain_fs(RainO v){   float z=texelFetch(TEX(0),ivec2((uint2(v.pos.xy))),0).r; if(z>0&&.1f/z<v.depth) discard; return float4(v.c*(1-v.q.x*v.q.x)*(1-v.q.y*v.q.y),0); }
layout(location=0) in float2 i_q; layout(location=1) in float3 i_c; layout(location=2) in float i_depth; layout(location=0) out float4 c0;
void main(){ RainO v; v.pos=gl_FragCoord; v.q=i_q; v.c=i_c; v.depth=i_depth; c0=rain_fs(v); }
#endif
