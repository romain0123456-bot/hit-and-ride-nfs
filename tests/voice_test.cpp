// The recorded engines: does every bike have its recording, and does it stay clean from idling to the limiter?   voice_test [game folder]
#include "sound.h"
#include <cstdio>
using namespace snd;
static int bad=0;
#define CHECK(x) do{ if(!(x)){ printf("line %d, engine %d: %s\n",__LINE__,b,#x); bad++; } }while(0)
int main(int c,char**v){
    const std::string root=c>1?v[1]:".";
    static const char*const FILES[]={"triple","four","cruiser","scrambler","single","supermoto","bagger"};          // in the order of engineSpec()
    for(int b=0;b<7;b++){
        CHECK(loadVoice(root+"/assets/moto/"+FILES[b]+".voice",b));
        Engine e; e.set(b,3+b); const auto&s=engineSpec(b); double power[4]={}; int count[4]={}; float peak=0, was=0, step=0;
        for(int i=0;i<int(SR*12);i++){          // idle 2 s, a pull of 4 s, 2 s on the limiter, throttle shut 4 s
            const float t=i/SR; const int part=t<2?0:t<6?1:t<8?2:3; const float up=part==0?0:part==1?(t-2)/4:part==2?1:1-(t-8)/4*.9f;
            const float x=e.tick(s.idle+up*(s.redline-s.idle),part==0?.05f:part==3?0:1,0,part==2);
            if(!std::isfinite(x)){ CHECK(std::isfinite(x)); break; }
            peak=std::max(peak,fabsf(x)); step=std::max(step,fabsf(x-was)); was=x; power[part]+=x*x; count[part]++; }
        double dB[4]; for(int k=0;k<4;k++) dB[k]=10*log10(power[k]/count[k]+1e-12);
        printf("%-10s idle %.1f, pull %.1f, limiter %.1f, shut %.1f dB, peak %.2f, largest step %.2f\n",FILES[b],dB[0],dB[1],dB[2],dB[3],peak,step);
        CHECK(peak<2.2f); CHECK(step<1.2f);          // no click between two stretches of the recording
        CHECK(dB[0]>-29&&dB[0]<-20); CHECK(dB[1]>-14&&dB[1]<-7); CHECK(dB[1]>dB[0]+9); CHECK(dB[3]<dB[1]-6);          // as loud as each other, and louder with the throttle open
    }
    {   // The bangs of the exhausts: recorded, sharp from the first moment, and bright. Below 1 kHz alone it is a thud, not a crack.
        int b=-1; CHECK(bangBank.load(root+"/assets/moto/bangs.pcm"));
        for(b=0;b<7&&!bad;b++) for(int stage=1;stage<4;stage++) for(uint32_t seed=1;seed<9;seed++){
            moto::Transient f; f.set(moto::Cue::Pop,.5f,.9f,stage,seed*7919,&exhaustKit(b)); CHECK(f.clip!=nullptr);
            float peak=0, last=0; int at=0; double all=0, high=0; Filter split(1500,.7f); const int n=int(f.duration()*SR);
            for(int i=0;i<=n;i++){ const float x=f.tick(i/SR); CHECK(std::isfinite(x)); split(x); if(fabsf(x)>peak){ peak=fabsf(x); at=i; } if(i<960){ all+=x*x; high+=split.hp*split.hp; } last=x; }
            CHECK(peak>.4f&&peak<1.1f); CHECK(at<SR*.02f); CHECK(high>all*.08); CHECK(fabsf(last)<.02f); }
    }
    printf(bad?"%d checks failed\n":"the voices are fine\n",bad); return bad?1:0; }
