#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

// The recorder waits for one command buffer at a time. This measures GPU
// work on identical simulation steps, not presentation, loading or the CPU.
struct RideBenchmark {
    bool enabled;
    float hour, rain;
    std::vector<double> samples;
    void sample(int frame,double before,double after){
        if(enabled && frame>=60 && after>before && std::isfinite(after))
            samples.push_back((after-before)*1000.);
    }
    bool report(int width,int height,float scale,int camera){
        if(!enabled) return true;
        if(samples.empty()){
            std::fprintf(stderr,"BENCH no valid GPU timestamps after warm-up\n");
            return false;
        }
        std::sort(samples.begin(),samples.end());
        auto percentile=[&](size_t p){return samples[(samples.size()*p+99)/100-1];};
        auto over=samples.end()-std::upper_bound(samples.begin(),samples.end(),1000./60.);
        std::printf("BENCH %dx%d scale=%.3f hour=%.2f rain=%.2f cam=%d samples=%zu GPU_ms p50=%.3f p95=%.3f over_16.67ms=%zu\n",
            width,height,scale,hour,rain,camera,samples.size(),percentile(50),percentile(95),size_t(over));
        return true;
    }
};
