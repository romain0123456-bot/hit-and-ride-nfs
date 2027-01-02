// Where the camera is: behind the rider, beside, in front, in the rider's eyes, or standing still at the roadside.
#pragma once
#include "renderer.h"
#include "ride_view.h"
#include "bike_pose.h"
enum CamMode { CHASE, SIDE, FRONT, EYES, ROADSIDE, ORBIT, DRONE, LOW, CRASH, GRID, POSTER, BACKVIEW };
struct CamRig { float yaw=0, fov=60, roll=0, h=0; float3 off=v3(0,0,0); bool fresh=true; float3 post=v3(0,0,0), eye=v3(0,0,0), look=v3(0,0,0), aim=v3(0,0,0); float postS=-1e9f, back=0; bool crash=false; float was=0, hold=0; LookAround around; float reach=1; };
inline Camera cameraFor(const Race&r,int who,int mode,CamRig&m,float dt,float t){
    const Track&T=*r.trk; const Body&b=r.b[who]; float3 pos=v3(b.x,b.y,b.z), f=v3(sinf(b.yaw),0,cosf(b.yaw)), rt=v3(cosf(b.yaw),0,-sinf(b.yaw)); Camera c; float v=b.speed; auto k=[&](float rate){ return m.fresh||dt<=0?1.f:1-expf(-dt*rate); };
    if(mode==EYES&&m.crash){ m.crash=false; m.back=0; m.fresh=true; }          // back on the bike and into his own eyes: a clean cut, a glide would sweep down over his own arms
    if(mode!=CRASH&&m.crash){ m.crash=false; m.back=1; m.off=m.eye-pos; m.yaw=atan2f(m.look.x-m.eye.x,m.look.z-m.eye.z); }
    if(mode==CHASE){
        float ahead=(r.openCity()||r.openDrag())?0.f:remainderf(atan2f(T.at(b.s+8+v*.55f,0).x-T.at(b.s,0).x,T.at(b.s+8+v*.55f,0).z-T.at(b.s,0).z)-b.yaw,6.2831853f); if(fabsf(ahead)>1.2f) ahead=0;
        const float heading=chaseHeading(b,who==0?r.driftAngle:0.f,ahead);
        // A bike that turns on the spot or slides round in a circle is watched from outside: the camera lets it turn instead of whirling along.
        const float turning=m.fresh||dt<=0?0.f:fabsf(remainderf(b.yaw-m.was,6.2831853f))/dt; m.was=b.yaw;
        const float round=who==0?.48f*sstep(.34f,.50f,fabsf(r.driftAngle)):0.f, hold=std::max(sstep(1.1f,1.9f,turning)*(1-sstep(1.8f,3.2f,fabsf(v))),round);
        if(m.fresh) m.hold=0; else if(dt>0) m.hold+=(hold-m.hold)*k(hold>m.hold?6.f:1.5f);
        m.yaw=m.fresh?heading:remainderf(m.yaw+remainderf(heading-m.yaw,6.2831853f)*k(10*powf(.04f,m.hold)),6.2831853f);
        const float3 g=v3(sinf(m.yaw),0,cosf(m.yaw)), gr=v3(cosf(m.yaw),0,-sinf(m.yaw));
        m.fov+=(rideFov(b,false)-m.fov)*k(b.nitro>0?6:3);
        m.roll+=(-b.lean*.07f-m.roll)*k(6);
        m.h+=(b.grade-m.h)*k(4);
        const Stance one=stanceOf(r,who); const float tipped=one.on?one.nose-one.up:b.pitch;          // on one wheel; what the springs do does not move the camera
        const float wh=std::max(0.f,-tipped-.04f), stp=std::max(0.f,tipped-.05f);
        // During a wheelie the bike & rider pivot back around the rear axle (~1.0 m back, +0.6 m up), so pull back & raise the chase camera cleanly!
        float back=3.85f+std::max(v,0.f)*.010f+(.45f*sstep(0.f,.35f,b.nitro))+wh*1.45f+stp*.35f;
        float liftY=1.64f+v*.002f-sinf(m.h)*back*.8f+wh*.82f-stp*.14f;
        float3 want=-g*back+v3(0,liftY,0)-gr*(b.lean*.20f);
        m.off+=(want-m.off)*k(wh>.05f?16.f:12.f);
        c.eye=pos+m.off;
        // Geometric anti-clipping guard: compute rider head/back world position under wheelie pitch and keep camera well clear behind it!
        const float rwz=-0.72f, rwy=0.31f;
        const float ph=wh>.005f?tipped:0.f, cp=cosf(ph), sp=sinf(ph);
        const float rdz=0.05f-rwz, rdy=1.35f-rwy;
        const float headZ=rwz+rdz*cp+rdy*sp, headY=rwy-rdz*sp+rdy*cp;
        const float3 riderHead=pos+f*headZ+v3(0,headY,0);
        const float3 toEye=c.eye-riderHead;
        const float minClear=2.35f+wh*.65f;
        const float alongBack=-dot(toEye,g);
        if(alongBack<minClear) c.eye-=g*(minClear-alongBack);
        if(c.eye.y<riderHead.y+.24f&&alongBack<minClear+.6f) c.eye.y=riderHead.y+.24f;
        c.at=pos+g*7+v3(0,1.02f+sinf(m.h)*5+wh*.62f,0)+gr*(b.lean*.95f); c.fov=m.fov; c.roll=m.roll;
        float sh=(v*v*.0000011f+(b.shake+(b.nitro>0?.35f:0))*.016f); c.eye+=v3(vnoise(t*11,1)-.5f,vnoise(t*13,2)-.5f,vnoise(t*12,3)-.5f)*sh*2;
        if(m.around.yaw!=0||m.around.lift!=0){          // the right stick: the whole view goes round the bike, and the further it goes the more the bike is in the middle of it
            const float a=m.around.yaw, l=m.around.lift, away=std::min(1.f,std::max(std::fabs(a)/1.05f,std::fabs(l))); const float3 hub=pos+v3(0,.85f,0);
            auto turn=[&](float3 p){ return v3(p.x*cosf(a)+p.z*sinf(a),p.y,p.z*cosf(a)-p.x*sinf(a)); };
            float3 e=turn(c.eye-hub); const float pull=1-.22f*std::max(0.f,l); e.x*=pull; e.z*=pull; e.y+=l>0?l*2.3f:l*.75f;
            c.eye=hub+e; c.at=hub+turn(c.at-hub)*(1-away); c.roll*=1-away; }
        else m.reach=1; }
    if(mode==SIDE){ c.eye=pos+rt*2.7f+f*.55f+v3(0,.85f,0); c.at=pos+v3(0,.82f,0); c.fov=50; }
    if(mode==FRONT){ c.eye=pos+f*4.4f-rt*1.2f+v3(0,.75f,0); c.at=pos+v3(0,.88f,0); c.fov=46; }
    if(mode==EYES){ m.roll+=(-(b.lean-(who==0?r.dip*.7f:0.f))*.75f-m.roll)*k(10); const float3 e=eyesOf(b,who==0?r.shift*(r.shift>0?.45f*(1-sstep(.08f,.35f,r.stoppie)):.6f):0.f);          // on the front wheel he keeps the bars in sight
        m.off=m.fresh?e:m.off+(e-m.off)*k(18);
        // Apply the exact same wheelie / stoppie pivot rotation as renderer.mm so 1st-person visor stays locked to the helmet!
        const Stance one=stanceOf(r,who);
        const float wh=one.on?0.f:std::max(0.f,-b.pitch-.05f), stp=one.on?0.f:std::max(0.f,b.pitch-.06f);
        // Keep the bars in peripheral view as the rider hangs off the seat.
        float px=m.off.x*.32f, py=m.off.y, pz=m.off.z-.10f;
        if(one.on){          // the same as bikePose: the springs, then the wheel he stands on
            auto turn=[&](float pivZ,float a){ const float dy=py-.31f, dz=pz-pivZ; py=.31f+dy*cosf(a)-dz*sinf(a); pz=pivZ+dy*sinf(a)+dz*cosf(a); };
            turn(-.72f,(one.fork-one.shock*SHOCK_SHOWN)/1.44f); py-=one.shock*SHOCK_SHOWN;
            if(one.up>0) turn(-.72f,-one.up); else if(one.nose>0) turn(.72f,one.nose);
        } else if(wh>.005f){
            const float pivY=0.31f, pivZ=-0.72f, dy=py-pivY, dz=pz-pivZ, cp=cosf(b.pitch), sp=sinf(b.pitch);
            py=pivY+dy*cp-dz*sp; pz=pivZ+dy*sp+dz*cp;
        } else if(stp>.005f){
            const float pivY=0.31f, pivZ=0.72f, dy=py-pivY, dz=pz-pivZ, cp=cosf(b.pitch), sp=sinf(b.pitch);
            py=pivY+dy*cp-dz*sp; pz=pivZ+dy*sp+dz*cp;
        }
        const float cl=cosf(b.lean),sl=sinf(b.lean),cg=cosf(b.grade),sg=sinf(b.grade), x=px*cl+py*sl, y=py*cl-px*sl, z=pz, sh=b.shake*.012f+(b.nitro>0?.004f:0);
        const float lookPitch=b.grade-b.pitch*(b.pitch>0.f?.28f+.30f*sstep(.30f,.60f,b.pitch):.45f);          // high on the front wheel he looks further down, past the bars
        c.eye=pos+rt*x+v3(0,y*cg+z*sg,0)+f*(z*cg-y*sg)+v3(vnoise(t*13,1)-.5f,vnoise(t*15,2)-.5f,vnoise(t*14,3)-.5f)*sh;
        c.at=c.eye+f*10+rt*(b.lean*1.6f)-v3(0,eyesGazeDrop(v)-sinf(lookPitch)*10,0); m.fov+=(rideFov(b,true)-m.fov)*k(5); c.fov=m.fov; c.roll=m.roll;
        if(std::fabs(m.around.head)>.002f||std::fabs(m.around.nod)>.002f){          // the right stick: the rider turns his head
            const float a=m.around.head; const float3 l=c.at-c.eye; c.at=c.eye+v3(l.x*cosf(a)+l.z*sinf(a),l.y+m.around.nod*3.5f,l.z*cosf(a)-l.x*sinf(a)); c.roll*=cosf(a); } }
    if(mode==ROADSIDE){ if(b.s>m.postS+34||b.s<m.postS-160||m.fresh){ m.postS=T.wrapS(b.s+95); int i=int(m.postS/40); float sd=h01(i,5)<.5f?-1:1; m.post=T.at(m.postS,sd*(T.def.half+2.6f)); m.post.y=std::max(m.post.y,T.ground(m.post.x,m.post.z))+.55f+1.5f*h01(i,6); } c.eye=m.post; c.at=pos+v3(0,.85f,0); float d=length(c.at-c.eye); c.fov=std::clamp(2*atanf(3.4f/std::max(d,3.f))*57.3f,8.f,58.f); }
    if(mode==ORBIT){ float a=t*.16f+.6f; c.eye=pos+v3(sinf(a)*4.6f,1.15f+.35f*sinf(t*.11f),cosf(a)*4.6f); c.at=pos+v3(0,.72f,0); c.fov=44; }
    if(mode==DRONE){ float a=b.yaw+2.65f+sinf(t*.17f)*.75f, r=9.5f+1.5f*sinf(t*.23f); m.yaw=m.fresh?a:remainderf(m.yaw+remainderf(a-m.yaw,6.2831853f)*k(1.6f),6.2831853f); float3 want=v3(sinf(m.yaw)*r,2.0f+.9f*sinf(t*.19f+1),cosf(m.yaw)*r); m.off=m.fresh?want:m.off+(want-m.off)*k(3); c.eye=pos+m.off; c.at=pos+f*3.5f+v3(0,.9f,0); c.fov=50; }
    // the home page: our rider in the middle of the picture, above the cards, the road running away to a horizon in the upper third
    if(mode==POSTER){ float a=b.yaw+sinf(t*.21f)*.13f; m.yaw=m.fresh?a:remainderf(m.yaw+remainderf(a-m.yaw,6.2831853f)*k(2.4f),6.2831853f); const float r=7.6f+.5f*sinf(t*.16f); m.h=m.fresh?b.grade:m.h+(b.grade-m.h)*k(3); float3 want=v3(-sinf(m.yaw)*r,1.62f+.16f*sinf(t*.13f+1)-sinf(m.h)*r*.8f,-cosf(m.yaw)*r); m.off=m.fresh?want:m.off+(want-m.off)*k(6); c.eye=pos+m.off; c.at=pos+v3(0,.70f,0)-v3(cosf(m.yaw),0,-sinf(m.yaw))*.25f; c.fov=50; }
    // the settings: close behind the rider, who stands on the right of the page, so that one can read his back
    if(mode==BACKVIEW){ m.yaw=m.fresh?b.yaw:remainderf(m.yaw+remainderf(b.yaw-m.yaw,6.2831853f)*k(6),6.2831853f); const float3 g=v3(sinf(m.yaw),0,cosf(m.yaw)), r=v3(g.z,0,-g.x); c.eye=pos-g*3.05f+v3(0,1.42f,0)+r*.10f; c.at=pos+v3(0,.92f,0)-r*1.12f; c.fov=42; }
    if(mode==LOW){ float3 want=f*6.2f+rt*1.9f+v3(0,.42f,0); m.off=m.fresh?want:m.off+(want-m.off)*k(5); c.eye=pos+m.off; c.at=pos+v3(0,.95f,0)-rt*.3f; c.fov=40; }
    // before the start: along the faces of the others, from the leader backwards
    if(mode==GRID){ float s=-1.5f-9.5f*(r.clock+6.6f); c.eye=T.at(s,-T.def.half+1.15f)+v3(0,1.02f,0); c.at=T.at(s-7.2f,.9f)+v3(0,.86f,0); c.fov=47; }
    // a crash: the camera is dragged along behind the rolling rider as if on a rope, and never jumps
    if(mode==CRASH){ float3 p=r.focus(who)+v3(0,.70f,0); if(m.fresh){ m.eye=p-f*5.2f+rt*1.6f+v3(0,1.5f,0); m.aim=p; } if(!m.crash){ m.crash=true; m.aim=m.fresh?p:v3(m.look.x,p.y,m.look.z); if(length(m.aim-p)>9) m.aim=p+normalize(m.aim-p)*9.f; } m.aim+=(p-m.aim)*k(7); float3 e=m.eye, to=v3(e.x-m.aim.x,0,e.z-m.aim.z); float d=std::max(.01f,length(to)), want=std::clamp(d,4.2f,6.4f);
        // on foot: the camera swings round behind him, so that we see where he is going; at the bike it moves to the place it will have while riding
        if((b.state==RUN&&b.stateT>.3f)||b.state==MOUNT){ const float3 w=v3(b.x-p.x,0,b.z-p.z); const float l=length(w), near_=b.state==MOUNT?1:sstep(7,2.2f,l); float3 u=l>.3f?w/l:f; u=u*(1-near_)+f*near_; u=length(u)>.05f?normalize(u):f; const float goal=atan2f(-u.x,-u.z)+(b.tip>0?-.55f:.55f)*(b.state==MOUNT?1-sstep(.9f,1.7f,b.stateT)*.8f:.6f), now_=atan2f(to.x,to.z), turn=std::clamp(remainderf(goal-now_,6.2831853f)*(1-expf(-dt*2.4f)),-2.6f*dt,2.6f*dt); to=v3(sinf(now_+turn),0,cosf(now_+turn))*d; e.x=m.aim.x+to.x; e.z=m.aim.z+to.z; want=std::clamp(d,3.7f,b.state==MOUNT?3.9f:4.4f); }
        float3 g=m.aim+to/d*want; g.y=m.aim.y+1.05f; float q=k(d>6.4f?14:3.5f); e.x+=(g.x-e.x)*q; e.z+=(g.z-e.z)*q; e.y+=(g.y-e.y)*k(3); m.eye=e; c.eye=e; c.at=m.aim; m.fov+=(54-m.fov)*k(3); c.fov=m.fov; c.roll=0; }
    else if(m.back>0){ m.back=std::max(0.f,m.back-dt/.8f); float u=m.back*m.back*(3-2*m.back); c.at+=(m.look-c.at)*u; }
    // turned to the side in a street: come closer to the bike rather than look through a house front
    if(mode==CHASE&&(m.around.yaw!=0||m.around.lift!=0)&&T.def.biome==CITY&&!cityGrid().onFastRoad(b.x,b.z,b.y)){
        const float3 hub=pos+v3(0,.85f,0), way=c.eye-hub; const float len=std::max(.1f,std::sqrt(way.x*way.x+way.z*way.z)); float open=1;
        for(float d=.5f;d<=len+.4f;d+=.25f) if(cityGrid().houseGap(b.x+way.x/len*d,b.z+way.z/len*d)<.4f){ open=std::clamp((d-.45f)/len,.25f,1.f); break; }
        m.reach=open<m.reach?open:m.reach+(open-m.reach)*k(3); c.eye=hub+way*m.reach; }
    if(mode!=ROADSIDE){
        const bool high=T.def.biome==CITY&&cityGrid().onFastRoad(b.x,b.z,b.y);           // on a bridge or in a tunnel the land does not count
        const float gh=high?cityGrid().surface(c.eye.x,c.eye.z,b.y+.3f)+.40f:(!T.h.empty()&&!T.dist.empty())
            ? (std::max(T.map(c.eye.x,c.eye.z),T.roadDist(c.eye.x,c.eye.z)<T.def.half+3?T.ground(c.eye.x,c.eye.z):-99.f)+.40f)
            : (T.ground(c.eye.x,c.eye.z,T.project(c.eye.x,c.eye.z,-1))+.40f);
        if(c.eye.y<gh) c.eye.y=gh;
    }
    // not for the rider's own eyes: they are where the bike is, and pushed off it they would leave his hands and handlebar half a metre to one side
    if(mode!=EYES&&T.def.biome==CITY&&!cityGrid().onFastRoad(b.x,b.z,b.y)){ float cx=c.eye.x, cz=c.eye.z; cityGrid().clampCamera(cx,cz); c.eye.x=cx; c.eye.z=cz; }      // never inside any of the 30 city building blocks
    m.fresh=false; if(mode!=CRASH) m.eye=c.eye; m.look=c.at; return c;
}
// the bike page: from the front left of the first bike in the queue, slowly swinging or controlled via orbit/zoom, with room for the writing on the left
inline Camera shedCamera(const Track&T,float3 pos,float yaw,float t,float orbit=0.f,float lift=0.f,float zoom=0.f){
    Camera c;
    const bool manual=fabsf(orbit)>.001f||fabsf(lift)>.001f||fabsf(zoom)>.001f;
    const float a=yaw-(.90f-(manual?0.f:.26f*cosf(t*.23f)))+orbit;
    const float R=std::clamp(4.25f-1.60f*zoom,2.45f,5.10f);
    float3 to=v3(-sinf(a),0,-cosf(a)), side=v3(to.z,0,-to.x);
    const float h=.86f+(manual?lift*1.25f:.22f*sinf(t*.17f+.4f));
    c.eye=pos-to*R+v3(0,h,0);
    c.eye.y=std::max(c.eye.y,T.ground(c.eye.x,c.eye.z,T.project(c.eye.x,c.eye.z,-1))+.35f);
    c.at=pos+v3(0,.60f,0)-side*(.80f*std::clamp(1.f-.45f*zoom,.35f,1.f));
    c.fov=std::clamp(38.f-6.f*zoom,30.f,44.f);
    return c;
}
