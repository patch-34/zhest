#pragma once
// ZHEST 0.3.0. Native port of ZHEST/ZHEST.jsfx 1.2.4.
// Audio-thread state. No JUCE dependency, allocation or wall clock calls.
#include "FailingCell.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace zhest {
enum Control { wave, duty, poly, attack, decay, sustain, release, arp, step,
               chord, vibrato, rate, output, crush, bits, glitch, count };
using Params = std::array<double, count>;
constexpr Params defaults {0,1,1,2,145,.44,160,0,54,1,0,5,-8,0,4,0};
constexpr double capacity = 180.0;

class Engine {
    struct Voice {
        Contact contact;
        int key=0, stage=0, seed=0x51d7;
        double velocity=0, phase=0, level=0, position=0, slope=0, pitch=0, last=0;
        uint64_t serial=0;
    };
    static constexpr int preview=2048;
    static constexpr double pi=3.14159265358979323846;
    std::array<Voice,16> voices{};
    std::array<uint64_t,2049> down{};
    std::array<double,2049> strength{};
    std::array<double,17> bends{}; // audition note uses virtual channel 17
    uint64_t serial=0;
    Params p=defaults;
    double sr=48000, spill=0, dc=0, prev=0, held=0, holdPhase=0, outGain=0;
    double wheel=0, sag=0, lfo=0, flutter=0, detune=0, power=1, fromPitch=0, fromPower=1;
    double blocker=0, smooth=0, fade=0, sagUp=0, sagDown=0, width=0, gain=0, steps=0;
    double aInc=0, dInc=0, arpInc=0;
    int64_t ticks=0;
    int testLeft=0, recovering=0, recoverTime=1, rising=0, riseTime=1;
    bool button=false, failing=false;
    void kill() {
        voices.fill(Voice{}); down.fill(0); bends.fill(0);
        serial=0; testLeft=0;
        spill=dc=prev=held=holdPhase=outGain=wheel=sag=detune=0;
        recovering=rising=0; power=1;
    }
    void silence(Voice& v) { spill+=v.last; v=Voice{}; }
    static double score(const Voice& v) {
        return !v.stage ? -1.0 : v.stage==4 ? v.level : 1.e12+v.serial;
    }
    void start(int k, double velocity) {
        auto* best=&voices.front();
        if (p[poly]>=.5)
            for (auto& v: voices) if (score(v)<score(*best)) best=&v;
        silence(*best);
        best->stage=1; best->key=k; best->serial=serial; best->velocity=velocity;
        best->contact.start(k,serial);
        best->pitch=440*std::exp2(((k==preview ? 62 : (k&127))-69)/12.0)/sr;
    }
    void noteOn(int k,double v) {
        down[k]=++serial; strength[k]=v; start(k,v);
    }
    void releaseVoice(Voice& v) {
        v.stage=4; v.slope=v.level/std::max(1.,p[release]*.001*sr);
    }
    void noteOff(int k) {
        down[k]=0; bool resume=false;
        for (auto& v: voices) if (v.stage && v.stage!=4 && v.key==k) {
            releaseVoice(v); resume=true;
        }
        if (resume && p[poly]<.5) {
            auto newest=std::max_element(down.begin(),down.end());
            if (*newest) {
                int n=int(newest-down.begin());
                start(n,strength[n]);
            }
        }
    }
    static double blep(double x,double d) {
        if (x<d) { double u=x/d; return u+u-u*u-1; }
        if (x>1-d) { double u=(x-1)/d; return u*u+2*u+1; }
        return 0;
    }
    double renderVoice(Voice& v,double ratio) {
        switch(v.stage) {
            case 1: if ((v.level+=aInc)>=1) { v.level=1; v.stage=2; } break;
            case 2: if ((v.level-=dInc)<=p[sustain] || dInc==0) {
                        v.level=p[sustain]; v.stage=3;
                    } break;
            case 3: v.level=p[sustain]; break;
            case 4: if ((v.level-=v.slope)<=0) { v.level=0; v.stage=0; } break;
        }
        const bool affected=failing && (ticks<54*sr || v.contact.downTime>0);
        double t=bends[v.key>>7];
        if (affected) { v.contact.tick(seconds(),1/sr); t+=v.contact.bend; }
        if (p[arp]>=.5) {
            int n=int(v.position);
            if (n==1) t+=p[chord]==0 ? 4 : p[chord]==1 ? 3 : 7;
            if (n==2) t+=p[chord]==2 ? 12 : 7;
            if ((v.position+=arpInc)>=3) v.position-=3;
        }
        double dt=std::min(.45,v.pitch*ratio*(t==0 ? 1 : std::exp2(t/12)));
        double ph=v.phase, val;
        if (p[wave]==0) {
            double ph2=ph-width;
            if (ph2<0) ph2+=1;
            val=((ph<width ? 2 : 0)-2*width+blep(ph,dt)-blep(ph2,dt))*.68;
        } else if (p[wave]==1) {
            val=1-4*std::abs(ph-.5);
        } else if (p[wave]==2) {
            dt=std::min(.98,dt*16);
            if (ph+dt>=1) {
                int bit=(v.seed^(v.seed>>1))&1;
                v.seed=(v.seed>>1)|(bit<<14);
            }
            val=(v.seed&1) ? .55 : -.55;
        } else val=2*ph-1-blep(ph,dt);
        if ((v.phase+=dt)>=1) v.phase-=1;
        if (p[crush]>=.5) val=std::floor((val+1)*steps*.5+.5)*2/steps-1;
        if (affected) val=v.contact.colourSample(val)*v.contact.level;
        v.last=val*v.level*v.velocity;
        return v.last;
    }
public:
    explicit Engine(bool independentContacts=false) : failing(independentContacts) { prepare(48000,capacity); }
    void setLowCharge(double duration) {
        if (!ticks) kill();
        ticks=std::llround(std::clamp(duration,0.,capacity)*sr);
        recovering=rising=0;
    }
    bool glitchActive() const { return sag>.16; }
    double seconds() const { return ticks/sr; }
    void resetVoices() { kill(); }
    void prepare(double sampleRate,double secondsLeft) {
        sr=sampleRate;
        blocker=std::exp(-2*pi*17/sr); smooth=1-std::exp(-1/(.004*sr));
        fade=std::exp(-1/(.001*sr));
        sagUp=1-std::exp(-1/(.34*sr)); sagDown=1-std::exp(-1/(.065*sr));
        recoverTime=std::max(1,int(.065*sr)); riseTime=std::max(1,int(.012*sr));
        restore(secondsLeft);
        set(p,false);
    }
    void restore(double s) {
        kill(); lfo=flutter=0;
        ticks=std::llround(std::clamp(s,0.,capacity)*sr);
    }
    void recharge() {
        if (ticks==0) kill();
        if(failing) for(auto& v:voices) if(v.stage) v.contact.recover();
        fromPitch=detune; recovering=recoverTime;
        fromPower=power; rising=riseTime;
        ticks=std::llround(capacity*sr);
    }
    void audition() {
        if (ticks>0) { noteOn(preview,.79); testLeft=int(.8*sr); }
    }
    void set(const Params& next,bool pressed) {
        if (p[poly]!=next[poly]) {
            for (auto& v: voices) silence(v);
            down.fill(0); testLeft=0;
        }
        p=next; button=pressed;
        aInc=1/std::max(1.,p[attack]*.001*sr);
        dInc=(1-p[sustain])/std::max(1.,p[decay]*.001*sr);
        arpInc=1/std::max(1.,p[step]*.001*sr);
        width=p[duty]==0 ? .125 : p[duty]==1 ? .25 : p[duty]==2 ? .5 : .75;
        gain=.58*std::pow(10.,p[output]/20); steps=std::exp2(p[bits])-1;
    }
    void midi(int status,int a,int b) {
        if (ticks==0 || unsigned(a)>127 || unsigned(b)>127) return;
        int ch=status&15, k=ch*128+a;
        switch (status&240) {
            case 144: if (b) noteOn(k,b/127.); else noteOff(k); break;
            case 128: noteOff(k); break;
            case 224: bends[ch]=(a+128*b-8192)/4096.; break;
            case 176:
                if (a==1) wheel=b/127.;
                if (a==121) wheel=bends[ch]=0;
                if (a==120 || a==123) {
                    std::fill_n(down.begin()+ch*128,128,0);
                    for (auto& v: voices) if (v.stage && (v.key>>7)==ch) {
                        if (a==120) silence(v);
                        else if (v.stage!=4) releaseVoice(v);
                    }
                }
        }
    }
    double sample() {
        if (!ticks) return 0;
        if (testLeft>0 && --testLeft==0) noteOff(preview);
        double target=std::max({p[glitch]*.01,button ? 1.:0.,wheel});
        sag+=(target-sag)*(target>sag ? sagUp : sagDown);
        lfo+=p[rate]/sr; lfo-=std::floor(lfo);
        flutter+=1/sr; if (flutter>=10) flutter-=10;
        double off=p[vibrato]*.01*std::sin(2*pi*lfo);
        if (sag>.0001) off+=sag*(-12+.34*std::sin(2*pi*flutter*5.7)+.09*std::sin(2*pi*flutter*17.1));
        if (ticks<.3*capacity*sr) {
            double weak=1-ticks/(.3*capacity*sr), age=capacity-seconds();
            double wow=.47*std::sin(3.39*age+.8*std::sin(2.3*age))
                +.30*std::sin(6.27*age)+.12*std::sin(26.51*age);
            detune=weak*(.38+1.55*weak)*wow-1.8*std::pow(weak,4);
            if (weak>.93) detune-=6*std::pow((weak-.93)/.07,3);
            if (failing) detune*=.32; // leave room for the contacts to diverge
        } else if (recovering>0) {
            --recovering;
            detune=fromPitch*.5*(1-std::cos(pi*recovering/recoverTime));
        } else detune=0;
        double ratio=std::exp2((off+detune)/12), mix=spill;
        spill*=fade;
        // Spend one tick per sounding frame across all voices, including release.
        // A held key at zero sustain and the DC blocker's residual are idle.
        bool sounding=false;
        for (auto& v: voices) if (v.stage) {
            mix+=renderVoice(v,ratio);
            sounding |= v.level>0;
        }
        holdPhase+=std::min(1.,48000*std::exp2(-4.6*sag)/sr);
        if (holdPhase>=1) { holdPhase-=1; held=mix; }
        mix+=(held-mix)*sag;
        outGain+=(gain-outGain)*smooth;
        double raw=mix*outGain;
        dc=raw-prev+blocker*dc; prev=raw;
        double peak=std::abs(dc);
        double y=peak<.78 ? dc : std::copysign(.78+.20*(1-1/(1+5*(peak-.78))),dc);
        if (sounding) --ticks;
        power=std::min(1.,ticks/(.012*sr));
        if (rising>0) { --rising; power*=1-(1-fromPower)*rising/riseTime; }
        y*=power;
        if (!ticks) kill();
        return y;
    }
};
} // namespace zhest
