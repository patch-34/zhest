#include "../Engine.h"
#include <cassert>
#include <cstdio>
#include <cmath>
using namespace zhest;

void testChord(Engine& e, bool on=true) {
    for(int key:{45,52,60,67}) e.midi(on?0x90:0x80,key,on?84:0);
}
int main(int argc,char** argv){
    for(int rateHz:{44100,48000,96000}){
        Engine dry,lab(true);
        dry.prepare(rateHz,55); lab.prepare(rateHz,55);
        for(int i=0;i<rateHz*3;i++)assert(lab.sample()==0 && dry.sample()==0);
        assert(lab.seconds()==55);
        testChord(dry);testChord(lab);
        for(int i=0;i<rateHz;i++)assert(lab.sample()==dry.sample());
        bool differs=false;
        for(int i=0;i<rateHz*50;i++){
            auto y=lab.sample();auto x=dry.sample();
            assert(std::isfinite(y)&&std::abs(y)<=.981);
            differs |= x!=y;
        }
        assert(differs && lab.seconds()==4 && dry.seconds()==lab.seconds());
        lab.recharge(); assert(lab.seconds()==180);
        double energy=0;
        for(int i=0;i<rateHz;i++)energy+=std::abs(lab.sample());
        assert(energy>10 && lab.seconds()==179);
        testChord(lab,false);
        for(int i=0;i<rateHz;i++)lab.sample();
        auto left=lab.seconds();
        assert(std::abs(left-178.84)<2./rateHz);
        for(int i=0;i<rateHz;i++)lab.sample();
        assert(lab.seconds()==left);
        lab.setLowCharge(18); testChord(lab);
        for(int i=0;i<rateHz*18;i++)lab.sample();
        assert(!lab.seconds()&&lab.sample()==0);lab.recharge();
        for(int i=0;i<rateHz;i++)assert(lab.sample()==0);
        // The four contacts must drop out in order and recover at different times.
        Contact c[4];
        for(int i=0;i<4;i++)c[i].start(60+i,i+1);
        for(int i=0;i<rateHz;i++)for(auto& v:c)v.tick(3.5,1./rateHz);
        assert(c[0].level>0 && !c[1].level && !c[2].level && c[3].level>0);
        for(auto& v:c)v.recover();
        for(int i=0;i<rateHz;i++)for(auto& v:c)v.tick(180,1./rateHz);
        for(auto& v:c)assert(v.level==1&&v.bend==0&&v.grit==0);
        std::printf("PASS %d Hz normal range, discharge, idle, tails, contact failures, recharge, cutoff\n",rateHz);
    }
    if (argc==2) {
        auto* file=std::fopen(argv[1],"wb");
        if(!file)return 1;
        const int hz=48000;
        for(bool split:{false,true}){
            Engine synth(split);
            synth.prepare(hz,18); testChord(synth);
            for(int i=0;i<hz*18;i++){
                if(i==15*hz)synth.recharge();
                if(i==17*hz)testChord(synth,false);
                float v=float(synth.sample());
                if(std::fwrite(&v,sizeof(v),1,file)!=1)return 2;
            }
        }
        std::fclose(file);
    }
}
