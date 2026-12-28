// Run four independent native engines with the timeline and the captured host calls.
#include "Engine.h"
#include <cassert>
#include <iostream>
#include <vector>
struct Event { int sample, status, a, b; };
struct Track {
    zhest::Engine engine;
    zhest::Params params = zhest::defaults;
    std::vector<Event> midi;
    std::vector<std::pair<double,double>> points;
    size_t next = 0;
    double peak[16]{};
    double value(double time) const {
        for(size_t i=1;i<points.size();++i) {
            auto [a,x]=points[i-1]; auto [b,y]=points[i];
            if(time<=b) return x+(y-x)*(time-a)/(b-a);
        }
        return points.back().second;
    }
};
int main() {
    Track tracks[4];
    char code;
    int index=-1;
    while(std::cin>>code) {
        if(code=='T') { int wave; std::cin>>index>>wave; tracks[index].params[zhest::wave]=wave; }
        else if(code=='P') { double t,v; std::cin>>t>>v; tracks[index].points.emplace_back(t,v); }
        else { assert(code=='E'); Event e{}; std::cin>>e.sample>>e.status>>e.a>>e.b; tracks[index].midi.push_back(e); }
    }
    assert(index==3);
    for(auto& tr:tracks) { assert(tr.points.size()==6 && tr.midi.size()>20); tr.engine.prepare(48000,180); }
    double peak=0;
    for(int sample=0; sample<32*48000; ++sample) {
        double mix=0;
        for(int i=0;i<4;++i) {
            auto& t=tracks[i];
            if(sample%128==0) {
                double v=t.value(sample/48000.);
                if(i<2) t.params[zhest::glitch]=100*v;
                else t.params[zhest::output]=-48+48*v;
                t.engine.set(t.params,false);
            }
            while(t.next<t.midi.size() && t.midi[t.next].sample==sample) {
                auto e=t.midi[t.next++]; t.engine.midi(e.status,e.a,e.b);
            }
            auto y=t.engine.sample();
            assert(std::isfinite(y));
            auto& p=t.peak[sample/96000];
            p=std::max(p,std::abs(y));
            mix+=.43*y;
            if(sample%192000==96000 && sample>=8*48000)
                assert(t.engine.glitchActive()==(i<2 && sample/192000==2+i));
        }
        peak=std::max(peak,std::abs(mix));
    }
    assert(peak<1);
    double left[4]{};
    for(int i=0;i<4;++i) {
        auto& t=tracks[i];
        // Derive the union of note spans plus the 160 ms release from the MIDI.
        int end=0, active=0, start=0, notes=0;
        for(auto event:t.midi) {
            if(event.status==0x90) start=event.sample;
            if(event.status==0x80) {
                int tail=std::min(32*48000,event.sample+7680);
                active+=tail-std::max(start,end);
                end=tail;
                ++notes;
            }
        }
        left[i]=t.engine.seconds();
        std::cout<<"Track "<<i+1<<" remaining "<<left[i]<<" s\n";
        assert(t.peak[i]>.01 && notes>0 && left[i]>153);
        assert(std::abs((180-left[i])*48000-active)<=notes+1);
        for(int bar=4;bar<16;++bar) assert(t.peak[bar]>.001);
        if(i>=2) assert(std::abs(t.value(10+i*4)*48-4)<.001);
    }
    tracks[3].engine.recharge();
    for(int i=0;i<4;++i) {
        auto& e=tracks[i].engine;
        double saved=e.seconds();
        assert(saved==(i==3?180:left[i]));
        e.restore(saved);
        for(int n=0;n<48000;++n) e.sample();
        assert(e.seconds()==saved);
    }
    std::cout<<"PASS: 32s MIDI, 4 engines, automation, independent recharge and timer restoration. Peak before panning "<<peak<<"\n";
}
