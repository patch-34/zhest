// Compile the same processor and editor, without a host wrapper, for synthetic input.
#include "../../../Native/Plugin.cpp"
#include <cstdio>
#include <cstdlib>

static void expect(bool ok,const char* what) {
    if (!ok) { std::fprintf(stderr,"FAIL %s\n",what); std::exit(1); }
}
int main() {
    j::ScopedJuceInitialiser_GUI gui;
    Processor proc;
    proc.prepareToPlay(48000,256);
    auto view=std::unique_ptr<j::AudioProcessorEditor>(proc.createEditor());
    const auto source=j::Desktop::getInstance().getMainMouseSource();
    auto event=[&](Point pt,int modifiers=0) {
        auto time=j::Time::getCurrentTime();
        return j::MouseEvent(source,pt,j::ModifierKeys(modifiers),1,0,0,0,0,
            view.get(),view.get(),time,pt,time,1,false);
    };
    auto press=[&](Point pt){view->mouseDown(event(pt,j::ModifierKeys::leftButtonModifier));};
    auto lift=[&](Point pt){view->mouseUp(event(pt));};
    auto click=[&](Point pt){press(pt);lift(pt);};
    auto drag=[&](Point pt,float distance) {
        press(pt);
        pt.y-=distance;
        view->mouseDrag(event(pt,j::ModifierKeys::leftButtonModifier));
        lift(pt);
    };
    auto value=[&](const char* id){return proc.params.getRawParameterValue(id)->load();};
    auto render=[&]{
        auto image=view->createComponentSnapshot(view->getLocalBounds(),false);
        expect(image.isValid(),"rendered image");
        return image;
    };
    auto save=[&](const char* name) {
        view->mouseExit(event({-1,-1}));
        auto img=render();
        auto file=j::File::getCurrentWorkingDirectory().getChildFile(j::String(name)+".png");
        j::FileOutputStream stream(file);
        stream.setPosition(0); stream.truncate();
        expect(stream.openedOk() && j::PNGImageFormat().writeImageToStream(img,stream),"write PNG");
    };
    j::AudioBuffer<float> block(2,256);
    j::MidiBuffer midi;
    auto tick=[&]{proc.processBlock(block,midi);};
    auto restore=[&](double seconds) {
        auto state=proc.params.copyState();
        state.setProperty("chargeSeconds",seconds,nullptr);
        j::MemoryBlock data;
        j::AudioProcessor::copyXmlToBinary(*state.createXml(),data);
        proc.setStateInformation(data.getData(),int(data.getSize()));
        tick();
    };
    struct Skin { const char* name; Point wave,arp,crush,small,big,red,test,cell; };
    const Skin skins[] {
        {"Board",{171,160},{118,255},{224,255},{594,102},{469,95},{544,258},{470,183},{347,273}},
        {"Radio",{604,76},{604,163},{604,250},{184,238},{110,110},{483,250},{300,260},{501,101}},
        {"Tape",{90,218},{148,218},{207,218},{449,78},{530,221},{328,148},{559,60},{362,259}}
    };
    Point corner{650,309},close{568,51},next{216,51};
    expect(proc.getParameters().size()==17,"parameter count");
    for (int k=0;k<3;++k) {
        const auto& s=skins[k];
        expect(value("case")==k,"case selection");
        save(s.name);
        auto still=render();
        expect(still.getPixelAt(320,220)!=still.getPixelAt(36,90),"panel decoded");
        view->mouseMove(event(s.wave));
        int diff=0;
        auto hovered=render();
        for (int y=-15;y<=15;++y) for (int x=-15;x<=15;++x) {
            int px=int(s.wave.x)+x,py=int(s.wave.y)+y;
            diff+=still.getPixelAt(px,py)!=hovered.getPixelAt(px,py);
        }
        expect(diff>35,"switch hover symbol");
        for (int i=1;i<=4;++i) { click(s.wave); expect(value("wave")==i%4,"wave cycle"); }
        for (int i: {1,0,2}) { click(s.arp); expect(value("arp")==1 && value("chord")==i,"arp cycle"); }
        click(s.arp); expect(!value("arp"),"arp off");
        for (int i: {8,4,2}) { click(s.crush); expect(value("crush")==1 && value("bits")==i,"crush cycle"); }
        click(s.crush); expect(!value("crush"),"crush off");
        drag(s.small,22); expect(value("release")>160,"release");
        drag(s.big,-40); expect(value("output")<-8,"output");
        press(s.red); expect(proc.pad.load(),"glitch down");
        lift({-10,-10}); expect(!proc.pad.load(),"release outside");
        click(s.test); tick(); expect(block.getMagnitude(0,0,256)>.001f,"audition audio");
        restore(0); expect(proc.secondsLeft()==0,"flat battery");
        click(s.cell); tick(); expect(proc.secondsLeft()>179,"replace battery");
        for (int i=0;i<z::count;++i) {
            auto* par=proc.params.getParameter(specs[i].id);
            par->setValueNotifyingHost(par->getDefaultValue());
        }
        click(corner);
        if (k==0) save("Inside");
        click({128,86}); expect(value("wave")==1,"inside waveform");
        j::MouseWheelDetails wheel{}; wheel.deltaY=-1;
        view->mouseWheelMove(event({128,86}),wheel);
        expect(value("wave")==0,"reverse with wheel");
        drag({470,202},22); expect(value("rate")>5,"inside drag");
        drag({470,202},-22);
        click(next);
        click(close);
        std::printf("PASS %s switches, hover, knobs, glitch, audition, cell, lid\n",s.name);
    }
    view->setSize(1020,510);
    click(corner*1.5f); click(next*1.5f); click(close*1.5f);
    expect(value("case")==1,"scaled corner and case");
    click(skins[1].wave*1.5f);
    expect(value("wave")==1,"scaled wave");
    restore(91.25);
    for(int i=0;i<64;++i) tick();
    expect(proc.secondsLeft()==91.25,"idle audio callbacks preserve restored charge");
    j::Thread::sleep(220);
    expect(proc.secondsLeft()==91.25,"idle UI preserves charge without callbacks");
    midi.addEvent(j::MidiMessage::noteOn(1,60,0.8f),64);
    tick();
    expect(proc.secondsLeft()==(91.25-192./48000),"MIDI sample offset");
    proc.reset();
    tick();
    const double left=proc.secondsLeft();
    expect(left==(91.25-192./48000),"reset and silence");
    j::MemoryBlock state;
    proc.getStateInformation(state);
    Processor clone;
    clone.setStateInformation(state.getData(),int(state.getSize()));
    expect(clone.params.getRawParameterValue("case")->load()==1,"case saved");
    expect(clone.params.getRawParameterValue("wave")->load()==1,"sound saved");
    expect(std::abs(clone.secondsLeft()-left)<1.e-8,"charge restored before prepare");
    clone.prepareToPlay(96000,256);
    clone.setNonRealtime(true);
    clone.processBlock(block,midi);
    expect(clone.secondsLeft()==left,"silent offline block after changing rate");
    midi.addEvent(j::MidiMessage::noteOn(1,64,0.8f),64);
    clone.processBlock(block,midi);
    expect(std::abs(clone.secondsLeft()-(left-192./96000))<1.e-8,"offline note timing");
    expect(proc.secondsLeft()==left,"independent battery state");
    std::puts("PASS charge, idle, sample offsets, offline render and project recall");
    press(skins[1].red*1.5f);
    expect(proc.pad.load(),"glitch held");
    view.reset();
    expect(!proc.pad.load(),"closing editor releases glitch");
    std::puts("PASS zoom, project recall and closing while pressed");
}
