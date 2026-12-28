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
    for(auto& tr:tracks) { assert(tr.points.size()==6 && tr.midi.size()>20); tr.engine.prepare(48000,180,0); }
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
    for(int i=0;i<4;++i) {
        auto& t=tracks[i];
        assert(t.peak[i]>.01 && t.engine.seconds()==148);
        for(int bar=4;bar<16;++bar) assert(t.peak[bar]>.001);
        if(i>=2) assert(std::abs(t.value(10+i*4)*48-4)<.001);
    }
    tracks[3].engine.recharge(32);
    for(int i=0;i<4;++i) {
        auto& e=tracks[i].engine;
        double saved=e.seconds();
        assert(saved==(i==3?180:148));
        e.restore(saved,512);
        e.sync(513);
        assert(std::abs(e.seconds()-(saved-1))<.001);
    }
    std::cout<<"PASS: 32s MIDI, 4 engines, automation, independent recharge and timer restoration. Peak before panning "<<peak<<"\n";
}
