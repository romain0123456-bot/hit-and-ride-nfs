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
    printf(bad?"%d checks failed\n":"the voices are fine\n",bad); return bad?1:0; }
