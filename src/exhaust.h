// The exhausts you can buy. Every bike has its own line in three stages, with its own voice and its own flame.
// With the exhaust it came with, a bike never spits fire and its recorded engine is left alone.
#pragma once
#include "career.h"
#include "math.h"

struct ExhaustKit {
    const char* stage[3]; const char* voice;      // what the workshop calls it, and how it sounds in a few words
    FlameSpec flame;
    float length, width;                          // of the flame at the last stage, metres
    int shots; float gap;                         // bangs in a row when the throttle shuts, and seconds between them
    float chatter;                                // crackles a second while the throttle stays shut
    float chest, bark, rasp;                      // timbre: the deep note and the sharp one (Hz), and how hard the pipe is driven 0..1
    float bang, ring;                             // one bang: its pitch (Hz), and how long it rings (1 = a tenth of a second)
};
// Seven exhausts for seven bikes, none like another. Colours: the heart of the flame, then its edges.
inline const ExhaustKit& exhaustKit(int model){          // in the order of bikeList()
    static const ExhaustKit K[7]={
        // triple: a dry howl and quick pairs of bangs, bright orange
        {{"HURLEUR INOX","HURLEUR 3-EN-1","HURLEUR TITANE"},"hurlement rauque, détonations par deux",
         {"ORANGE VIF",v3(1.f,.66f,.32f),v3(1.f,.30f,.03f),0xFF8430}, .86f,.100f, 2,.085f,3.0f, 165,1050,.62f, 165,.90f},
        // four: shrill, a burst of three sharp cracks, a long thin blue blade
        {{"LAME CARBONE","LAME 4-EN-2-EN-1","LAME COURSE"},"cri aigu de course, trois claquements secs",
         {"LAME BLEUE",v3(.72f,.86f,1.f),v3(.10f,.34f,1.f),0x3C7CFF}, 1.00f,.070f, 3,.055f,4.2f, 230,2100,.55f, 235,.62f},
        // old V-twin: one heavy shot at a time, wide and deep red
        {{"CANON COURT","CANON DOUBLE","CANON LIBRE"},"grave et lourd, un seul coup de canon",
         {"ROUGE BRAISE",v3(1.f,.40f,.10f),v3(1.f,.055f,.012f),0xFF3A12}, .70f,.155f, 1,.15f,1.4f, 74,430,.80f, 84,1.75f},
        // 270 degree twin: hollow, bushy yellow flame
        {{"PISTE HAUTE","PISTE RALLYE","PISTE FACTORY"},"creux et rugueux, grosses bouffées jaunes",
         {"JAUNE SABLE",v3(1.f,.90f,.52f),v3(1.f,.56f,.05f),0xFFB428}, .66f,.130f, 2,.120f,2.4f, 108,690,.70f, 128,1.20f},
        // single: short, round, one thump for every stroke
        {{"PÉTOIRE COURTE","PÉTOIRE CROSS","PÉTOIRE OUVERTE"},"claque du mono, petites flammes vives",
         {"VERT CUIVRE",v3(.82f,1.f,.62f),v3(.10f,.90f,.34f),0x34E070}, .52f,.090f, 1,.10f,5.0f, 128,860,.74f, 152,.95f},
        // supermoto: a machine gun in violet
        {{"MINUIT SLIP-ON","MINUIT MEGAPHONE","MINUIT FULL RACE"},"bicylindre sec, rafale de quatre",
         {"VIOLET MINUIT",v3(.80f,.62f,1.f),v3(.62f,.10f,1.f),0xA040FF}, .84f,.092f, 4,.062f,3.6f, 118,1250,.70f, 142,.78f},
        // big tourer: slow thunder, a long golden cloud
        {{"TONNERRE 2-EN-1","TONNERRE LONG","TONNERRE LIBRE"},"tonnerre très grave, deux coups espacés",
         {"OR ET ROUGE",v3(1.f,.78f,.30f),v3(1.f,.20f,.03f),0xFF9A20}, .92f,.165f, 2,.165f,1.2f, 62,340,.78f, 70,2.00f},
    };
    return K[std::clamp(model,0,6)];
}
FlameSpec flameOf(int flame,int model);           // flame 0 = the colours of the bike's own exhaust

// Length of the flame in metres: stage of the exhaust, and how hard it burns just now (0..1.35)
inline float flameReach(const ExhaustKit& kit,int stage,float burn){ return kit.length*(.46f+.18f*std::clamp(stage,1,3))*(.35f+.65f*std::min(burn,1.3f)); }

// How full of pressure the turbo is, 0..1. It needs revs and an open throttle, and takes a moment: that is the kick one feels.
// The same numbers drive the push of the bike and the whistle.
inline float spoolStep(float spool,int stage,float rpm,float gas,float dt){
    if(stage<=0) return 0;
    const float want=std::clamp(gas,0.f,1.f)*sstep(.20f,.52f,rpm), rate=want>spool?3.6f-.5f*stage:5.5f;
    return spool+(want-spool)*(1-expf(-dt*rate));
}
inline constexpr float TURBO_PULL[4]={0,.18f,.31f,.46f};          // extra torque at full pressure
