#include "Engine.h"
#include <cstdio>
#include <cstdlib>
using namespace zhest;

static void check(bool pass, const char* name) {
    if (!pass) { std::fprintf(stderr,"FAIL %s\n",name); std::exit(1); }
}
static double play(Engine& e, int n) {
    double energy=0;
    while (n-->0) {
        double y=e.sample();
        check(std::isfinite(y) && std::abs(y)<=.981,"finite bounded output");
        energy+=y*y;
    }
    return energy;
}
int main() {
    for (int sr: {44100,48000,96000}) {
        Engine e;
        for (int w=0; w<4; ++w) {
            auto p=defaults; p[wave]=w;
            e.prepare(sr,180); e.set(p,false);
            check(play(e,128)==0,"initial silence");
            e.midi(0x90,69,110);
            check(play(e,sr/2)>1,"sustained sound");
            e.midi(0x90,69,0);
            play(e,sr);
            check(play(e,100)<1e-15,"note off");
            e.restore(180);
            p[arp]=p[crush]=1; e.set(p,true);
            for (int k=40;k<64;++k) e.midi(0x90,k,100);
            check(play(e,sr/4)>.01,"voice stealing + arp + crush");
            e.midi(0xb0,120,0);
            play(e,sr);
            check(play(e,100)<1e-15,"all sound off");
        }
        e.set(defaults,false);
        e.restore(1); e.midi(0x90,60,127);
        check(play(e,sr/2)>.01,"weak battery");
        e.recharge();
        check(e.seconds()==180 && play(e,sr/2)>.1,"recharge keeps held note");
        check(e.seconds()==179.5,"sample clock");
        e.restore(1);
        check(play(e,sr)==0 && e.seconds()==1,"weak battery waits for a note");
        e.midi(0x90,60,127);
        play(e,sr);
        check(e.seconds()==0 && play(e,64)==0,"cutoff");
        e.midi(0x90,60,127); e.audition();
        check(play(e,sr)==0,"dead cell ignores MIDI and audition");
        e.recharge();
        check(play(e,1024)==0,"no stale notes after reboot");
        e.audition(); check(play(e,sr/2)>.1,"audition");
        play(e,sr);
        check(std::abs(e.seconds()-(180-.8-.16))<3./sr,"audition plus release only");
        e.restore(180);
        if (sr==48000)
            check(play(e,300*sr)==0 && e.seconds()==180,"five minutes of idle processing");
        e.set(defaults,true); e.midi(0xb0,1,127);
        play(e,sr);
        check(e.seconds()==180,"glitch and CC without notes");
        e.set(defaults,false); e.midi(0xb0,1,0);
        e.midi(0x90,60,100); e.midi(0x90,67,100);
        play(e,sr);
        check(e.seconds()==179,"two simultaneous voices spend one second");
        e.midi(0x80,60,0); e.midi(0x80,67,0);
        play(e,sr);
        const auto rested=e.seconds();
        check(std::abs(rested-178.84)<2./sr,"release counts once");
        play(e,sr);
        check(e.seconds()==rested,"gap after release");
        auto silent=defaults; silent[sustain]=0;
        e.set(silent,false); e.midi(0x90,65,127);
        play(e,sr);
        const auto decayed=e.seconds();
        check(decayed<rested && decayed>rested-.15,"attack and decay");
        play(e,sr);
        check(e.seconds()==decayed,"held zero sustain is idle");
        e.resetVoices(); play(e,sr);
        check(e.seconds()==decayed,"transport reset leaves charge intact");
        auto p=defaults; p[poly]=0;
        e.restore(180); e.set(p,false);
        e.midi(0x90,60,127); play(e,500);
        e.midi(0x90,64,100); play(e,500); e.midi(0x80,64,0);
        play(e,sr/2); check(play(e,sr/2)>.1,"mono fallback");
        std::printf("PASS %d Hz\n",sr);
    }
}
