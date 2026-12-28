// Exercise the actual JSFX in ysfx, with Native 0.3.0 as the timing reference.
#include "ysfx.h"
#include "Engine.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <vector>

static void check(bool ok,const char *msg) {
    if (!ok) { std::fprintf(stderr,"FAIL: %s\n",msg); std::exit(1); }
}
struct Synth {
    ysfx_config_u config{ysfx_config_new()};
    ysfx_u fx{ysfx_new(config.get())};
    int rate;
    explicit Synth(int sr):rate(sr) {
        ysfx_set_log_reporter(config.get(),[](intptr_t,ysfx_log_level,const char *s){std::fprintf(stderr,"%s\n",s);});
        check(ysfx_load_file(fx.get(),"ZHEST/ZHEST.jsfx",0),"load file");
        check(ysfx_compile(fx.get(),0),"compile JSFX");
        ysfx_set_sample_rate(fx.get(),rate);
        ysfx_set_block_size(fx.get(),512);
        ysfx_init(fx.get());
    }
    double& var(const char *name) {
        auto v=ysfx_find_var(fx.get(),name);
        check(v,name);
        return *v;
    }
    void send(int st,int a,int b,uint32_t offset=0) {
        uint8_t bytes[]{uint8_t(st),uint8_t(a),uint8_t(b)};
        ysfx_midi_event_t ev{0,offset,3,bytes};
        check(ysfx_send_midi(fx.get(),&ev),"send MIDI");
    }
    double run(int frames) {
        double l[512],r[512],*out[]={l,r};
        double peak=0;
        while(frames>0) {
            int n=std::min(frames,512);
            ysfx_process_double(fx.get(),nullptr,out,0,2,n);
            for(int i=0;i<n;++i) {
                check(std::isfinite(l[i]) && l[i]==r[i],"finite stereo output");
                peak=std::max(peak,std::abs(l[i]));
            }
            frames-=n;
        }
        return peak;
    }
    double left(){return var("remaining");}
};
static void battery(int sr) {
    Synth s(sr);
    check(s.run(sr==48000?300*sr:sr)==0 && s.left()==180,"idle charge");
    s.send(0xb0,1,127);
    s.run(sr);
    check(s.left()==180,"CC alone");
    s.send(0xb0,1,0);
    s.send(0x90,60,110,35); s.send(0x90,67,90,35);
    check(s.run(sr+35)>.01 && s.left()==179,"polyphony and MIDI offset");
    s.send(0x80,60,0); s.send(0x90,67,0);
    s.run(sr);
    double saved=s.left();
    check(std::abs(saved-178.84)<2./sr,"release");
    s.run(sr);
    check(s.left()==saved,"gap after release");
    ysfx_state_u state{ysfx_save_state(s.fx.get())};
    Synth other(sr);
    check(state && state->data_size==4,"one-float format");
    // Same four bytes as Low_Battery.RPP, and a legacy project without JS_SER.
    ysfx_state_t old{};
    uint8_t data[]={0x9a,0x99,0x81,0x41};
    old.data=data;
    check(ysfx_load_state(other.fx.get(),&old),"empty state");
    other.run(64);
    check(other.left()==180,"empty state keeps full charge");
    old.data_size=4;
    check(ysfx_load_state(other.fx.get(),&old),"demo state");
    other.run(64);
    check(std::abs(other.left()-16.2)<2./sr,"9 percent demo");
    for(auto& byte:data) byte=0;
    check(ysfx_load_state(other.fx.get(),&old),"dead state");
    other.run(64);
    check(other.left()==0,"empty cell recalled");
    check(ysfx_load_state(other.fx.get(),state.get()),"state");
    other.run(512);
    check(std::abs(other.left()-saved)<2./sr,"charge round trip");
    other.var("boot_request")+=1;
    other.run(512);
    check(other.left()==180 && s.left()==saved,"independent recharge");
    other.var("tryit")+=1;
    check(other.run(2*sr)>.01 && std::abs(other.left()-179.04)<3./sr,"test note");
    ysfx_slider_set_value(s.fx.get(),5,0);
    s.send(0x90,64,100);
    s.run(sr);
    const double decayed=s.left();
    s.run(sr);
    check(decayed<saved && decayed>saved-.15 && s.left()==decayed,"zero sustain");
    s.var("ticks")=sr/2;
    s.send(0x90,61,100);
    ysfx_slider_set_value(s.fx.get(),5,0.44);
    check(s.run(sr)>.001 && s.left()==0 && s.run(sr)==0,"cutoff");
    s.var("boot_request")+=1;
    check(s.run(512)==0 && s.left()==180,"restart");
    std::printf("PASS %d Hz, idle, chord, offset, release, recall, recharge, audition, zero sustain, cutoff\n",sr);
}

struct Msg { int sample,st,a,b; };
static void session() {
    std::ifstream file("reference/Checks/0.3.0/Timeline.RPP");
    std::vector<std::vector<Msg>> tracks;
    int sample=0;
    for(std::string line;std::getline(file,line);) {
        std::istringstream input(line);
        std::string key;
        input>>key;
        if(key=="<TRACK") tracks.emplace_back();
        if(key=="POSITION"){ int sec; input>>sec; sample=sec*48000; }
        if(key=="E") {
            int dt,st,a,b;
            check(bool(input>>dt>>std::hex>>st>>a>>b),"MIDI data");
            sample+=dt*25; // 120 BPM, 960 ticks per quarter note
            tracks.back().push_back({sample,st,a,b});
        }
    }
    check(tracks.size()==4,"four tracks");
    for(int i=0;i<4;++i) {
        Synth s(48000);
        zhest::Engine native;
        auto p=zhest::defaults;
        const int wave[]={0,3,1,0};
        p[zhest::wave]=wave[i];
        ysfx_slider_set_value(s.fx.get(),0,wave[i]);
        size_t next=0;
        double peak=0;
        for(int t=0;t<32*48000;t+=128) {
            double pos=t/48000.-(8+i*4);
            double amount=std::clamp(std::min(pos,4-pos),0.,1.);
            if(i<2) p[zhest::glitch]=100*amount;
            else p[zhest::output]=-8-36*amount;
            native.set(p,false);
            ysfx_slider_set_value(s.fx.get(),15,p[zhest::glitch]);
            ysfx_slider_set_value(s.fx.get(),12,p[zhest::output]);
            for(int k=0;k<128;k++) {
                while(next<tracks[i].size() && tracks[i][next].sample==t+k) {
                    const auto& m=tracks[i][next++];
                    s.send(m.st,m.a,m.b,k);
                    native.midi(m.st,m.a,m.b);
                }
                native.sample();
            }
            peak=std::max(peak,s.run(128));
        }
        std::printf("Track %d: JSFX %.6f s, native %.6f s\n",i+1,s.left(),native.seconds());
        check(peak>.01 && next>50 && std::abs(s.left()-native.seconds())<.002,"charge vs native");
    }
}
int main() {
    for(int sr:{44100,48000,96000}) battery(sr);
    session();
}
