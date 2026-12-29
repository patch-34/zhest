#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace zhest {
// One contact per voice, fed by a single battery. No random clock, memory
// allocation, or DSP dependency on UI redraws or host block boundaries.
struct Contact {
    int role=0;
    double age=0, colour=0, level=1, bend=0, grit=0, gate=1, drop=0;
    double downTime=0, returnTime=0, oldBend=0, oldLevel=1, oldGrit=0;
    static double fade(double x) {
        x=std::clamp(x,0.,1.);
        return x*x*(3-2*x);
    }
    void start(int key, uint64_t order) {
        // Successive contacts take different loads, including repeated pitches.
        role=int((order-1)%4);
        colour=double((key*37u+order*71u)%109u)/109.;
    }
    void recover() {
        if(bend==0 && level==1 && grit==0) return;
        oldBend=bend; oldLevel=level; oldGrit=grit;
        returnTime=.075+.058*role+.055*colour;
        downTime=returnTime;
    }
    void tick(double seconds,double dt) {
        if(seconds>=54) {
            if(downTime>0) {
                downTime=std::max(0.,downTime-dt);
                const double k=fade(downTime/returnTime);
                bend=oldBend*k; level=1+(oldLevel-1)*k; grit=oldGrit*k;
                if(!downTime){ gate=1; drop=0; }
            }
            return;
        }
        age+=dt;
        constexpr double tau=6.283185307179586;
        const double wobble=std::sin(tau*(age*(.41+.62*colour)+colour))
              +.31*std::sin(tau*(age*(3.1+colour)+colour*.73));
        const double loose=std::sin(tau*(age*(2.5+colour*3)+colour))
              +.53*std::sin(tau*age*(7.6+colour*4));
        const double weak=fade((54-seconds)/46);
        // First a pitch swim, then a dirty contact. Keep the first note as
        // an anchor almost to the end, even when the other contacts fail.
        const double depth=role==0?.11:role==1?.52:.29;
        const double skips=fade(((role==1?36.:22.)-seconds)/15.);
        const double target=loose < (-1.56+skips*(role==1?1.29:.70)) ? 0. : 1.;
        gate+=(target-gate)*std::min(1.,dt/.003);
        const double slipped=(role==2||role==3) && seconds<(role==2?16.:11.)
                             && wobble<.18 ? 1. : 0.;
        drop+=(slipped-drop)*std::min(1.,dt/(slipped?.012:.039));
        bend=weak*depth*wobble-12.*drop;
        grit=fade(((role==2?27.:17.)-seconds)/13.)*(role==0?.3:.95);
        constexpr double off[4]={.15,7.5,4.6,2.2};
        level=(1-skips*(1-gate))*fade((seconds-off[role])/.39);
    }
    double colourSample(double s) const {
        // Five levels including real zero. Blend avoids a hard threshold.
        return s+grit*(std::round(s*2)*.5-s);
    }
};
}
