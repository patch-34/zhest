#include <clap/clap.h>
#include <dlfcn.h>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <cassert>
#include <string>
#include <algorithm>
#include <Cocoa/Cocoa.h>

int main(int argc,char** argv) {
    assert(argc==2);
    [NSApplication sharedApplication];
    std::string dir=argv[1];
    auto lib=dlopen((dir+"/Contents/MacOS/P34 ZHEST Lab").c_str(), RTLD_NOW|RTLD_LOCAL);
    if(!lib){ std::fprintf(stderr,"%s\n",dlerror());return 1; }
    auto entry=static_cast<const clap_plugin_entry_t*>(dlsym(lib,"clap_entry"));
    assert(entry && entry->init(dir.c_str()));
    auto factory=static_cast<const clap_plugin_factory_t*>(entry->get_factory(CLAP_PLUGIN_FACTORY_ID));
    assert(factory && factory->get_plugin_count(factory)==1);
    auto desc=factory->get_plugin_descriptor(factory,0);
    assert(desc && std::strcmp(desc->id,"com.patch34.zhest.lab")==0);
    clap_host_t host{};
    host.clap_version=CLAP_VERSION; host.name="ZHEST test";host.vendor="patch34";
    host.url="https://github.com/patch-34/zhest";host.version="1";
    host.get_extension=[](const clap_host_t*,const char*)->const void*{return nullptr;};
    host.request_process=host.request_restart=host.request_callback=[](const clap_host_t*){};
    auto plugin=factory->create_plugin(factory,&host,desc->id);
    assert(plugin && plugin->init(plugin));
    auto state=static_cast<const clap_plugin_state_t*>(plugin->get_extension(plugin,CLAP_EXT_STATE));
    assert(state);
    std::string data;
    clap_ostream_t sink{&data,[](const clap_ostream_t* o,const void* p,uint64_t n)->int64_t{
        static_cast<std::string*>(o->ctx)->append(static_cast<const char*>(p),n);return n;
    }};
    assert(state->save(plugin,&sink));
    auto pos=data.find("chargeSeconds=\"180");
    assert(pos!=std::string::npos);
    data.replace(pos+15,3,"018");
    std::string blob=data;
    clap_istream_t source{&blob,[](const clap_istream_t* s,void* dst,uint64_t n)->int64_t{
        auto& b=*static_cast<std::string*>(s->ctx);
        size_t len=std::min<size_t>(n,b.size());std::memcpy(dst,b.data(),len);
        b.erase(0,len);return len;
    }};
    assert(state->load(plugin,&source));
    constexpr int N=480;
    assert(plugin->activate(plugin,48000,N,N) && plugin->start_processing(plugin));
    clap_event_midi_t events[4]{};
    for(int i=0;i<4;i++){
        events[i].header={sizeof(clap_event_midi_t),0,CLAP_CORE_EVENT_SPACE_ID,CLAP_EVENT_MIDI,0};
        events[i].data[0]=0x90;events[i].data[1]=45+7*i;events[i].data[2]=87;
    }
    clap_input_events_t input{};
    input.size=[](const clap_input_events_t* i)->uint32_t{return i->ctx?4:0;};
    input.get=[](const clap_input_events_t* i,uint32_t j)->const clap_event_header_t*{
        return &static_cast<clap_event_midi_t*>(i->ctx)[j].header;
    };
    clap_output_events_t output{};
    output.try_push=[](const clap_output_events_t*,const clap_event_header_t*){return true;};
    float left[N]{},right[N]{};float* channels[]={left,right};
    clap_audio_buffer_t audio{};audio.data32=channels;audio.channel_count=2;
    clap_process_t p{};p.audio_outputs=&audio;p.audio_outputs_count=1;
    p.frames_count=N;p.in_events=&input;p.out_events=&output;
    double energy=0, tail=0;
    for(int block=0;block<1860;block++){
        p.steady_time=block*N;input.ctx=block==10?events:nullptr;
        assert(plugin->process(plugin,&p)!=CLAP_PROCESS_ERROR);
        for(int i=0;i<N;i++){
            assert(std::isfinite(left[i]) && left[i]==right[i]);
            if(block<10)assert(left[i]==0);
            if(block>1810)tail+=std::abs(left[i]);else energy+=left[i]*left[i];
        }
    }
    plugin->stop_processing(plugin);plugin->deactivate(plugin);
    data.clear();assert(state->save(plugin,&sink));
    assert(energy>5 && tail==0 && data.find("chargeSeconds=\"0")!=std::string::npos);
    plugin->destroy(plugin); entry->deinit();
    std::puts("PASS CLAP factory, state, stereo MIDI chord, 18s discharge, zero output after cutoff");
}
