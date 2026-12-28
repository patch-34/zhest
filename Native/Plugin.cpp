// ZHEST Native, macOS prototype 0.2.0
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
#include "BinaryData.h"
#include <chrono>

namespace {
namespace j = juce;
using APVTS = j::AudioProcessorValueTreeState;
struct Spec {
    const char* id;
    const char* name;
    float lo, hi, step;
    const char* unit;
    const char* options;
};
// Stable IDs match both formats. The order follows the first 16 JSFX sliders.
constexpr Spec specs[] {
    {"wave","Waveform",0,3,1,"","Pulse|Triangle|Noise|Saw"},
    {"duty","Pulse duty",0,3,1,"","12.5%|25%|50%|75%"},
    {"poly","Voices",0,1,1,"","Mono|Poly"},
    {"attack","Attack",0,500,1," ms",""},
    {"decay","Decay",0,2000,1," ms",""},
    {"sustain","Sustain",0,1,.01f,"",""},
    {"release","Release",0,3000,1," ms",""},
    {"arp","Arpeggio",0,1,1,"","Off|On"},
    {"step","Arp step",20,200,1," ms",""},
    {"chord","Chord",0,2,1,"","Major|Minor|Fifth"},
    {"vibrato","Vibrato",0,100,1," ct",""},
    {"rate","Rate",0,20,.1f," Hz",""},
    {"output","Output",-48,0,.5f," dB",""},
    {"crush","Bitcrush",0,1,1,"","Off|On"},
    {"bits","Bits",2,16,1,"",""},
    {"glitch","Manual glitch",0,100,1," %",""}
};
static_assert(std::size(specs)==zhest::count);
APVTS::ParameterLayout makeLayout() {
    APVTS::ParameterLayout layout;
    for (int i=0;i<zhest::count;++i) {
        const auto& s=specs[i];
        const j::ParameterID id{s.id,1};
        if (*s.options) {
            auto choices=j::StringArray::fromTokens(j::String(s.options),"|","");
            layout.add(std::make_unique<j::AudioParameterChoice>(id,s.name,choices,int(zhest::defaults[i])));
        } else {
            layout.add(std::make_unique<j::AudioParameterFloat>(id,s.name,
                j::NormalisableRange<float>{s.lo,s.hi,s.step},float(zhest::defaults[i]),
                j::AudioParameterFloatAttributes{}.withLabel(s.unit)));
        }
    }
    // Append the cosmetic parameter without renumbering the v1 sound controls.
    layout.add(std::make_unique<j::AudioParameterChoice>(j::ParameterID{"case",2},"Case",
        j::StringArray{"Board","Radio","Tape"},0));
    return layout;
}
double nowSeconds() {
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

class Processor final : public j::AudioProcessor {
    zhest::Engine engine;
    std::array<std::atomic<float>*,zhest::count> raw{};
    std::atomic<double> published{180}, expiry{0}, pending{-1};
    std::atomic<bool> resetRequested{false};
public:
    APVTS params{*this,nullptr,"ZHEST",makeLayout()};
    std::atomic<bool> test{false},charge{false},pad{false},sagVisible{false};
    Processor() : AudioProcessor(BusesProperties().withOutput("Output",j::AudioChannelSet::stereo(),true)) {
        for (int i=0;i<zhest::count;++i) raw[i]=params.getRawParameterValue(specs[i].id);
    }
    const j::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.2; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const j::String getProgramName(int) override { return {}; }
    void changeProgramName(int,const j::String&) override {}
    bool hasEditor() const override { return true; }
    j::AudioProcessorEditor* createEditor() override;
    bool isBusesLayoutSupported(const BusesLayout& b) const override {
        auto out=b.getMainOutputChannelSet();
        return b.getMainInputChannelSet().isDisabled()
            && (out==j::AudioChannelSet::stereo() || out==j::AudioChannelSet::mono());
    }
    double secondsLeft() const {
        const double saved=pending.load();
        if (saved>=0) return saved;
        if (charge.load()) return zhest::capacity;
        const double end=expiry.load();
        return end>0 ? std::clamp(end-nowSeconds(),0.,published.load()) : published.load();
    }
    void prepareToPlay(double sr,int) override {
        const double left=secondsLeft(), now=nowSeconds();
        engine.prepare(sr,left,now);
        published.store(left); expiry.store(now+left);
    }
    void releaseResources() override { resetRequested.store(true); }
    void reset() override { resetRequested.store(true); }
    void processBlock(j::AudioBuffer<float>& audio,j::MidiBuffer& midi) override {
        j::ScopedNoDenormals noDenormals;
        const double now=nowSeconds();
        if (resetRequested.exchange(false)) engine.resetVoices();
        const double saved=pending.exchange(-1);
        if (saved>=0) engine.restore(saved,now);
        if (!isNonRealtime()) engine.sync(now);
        if (charge.exchange(false)) engine.recharge(now);
        zhest::Params values{};
        for (int i=0;i<zhest::count;++i) values[i]=raw[i]->load();
        engine.set(values,pad.load());
        if (test.exchange(false)) engine.audition();

        const int n=audio.getNumSamples();
        int cursor=0;
        auto outputs=audio.getArrayOfWritePointers();
        auto renderTo=[&](int end) {
            while (cursor<end) {
                const auto sample=float(engine.sample());
                for (int c=0;c<audio.getNumChannels();++c) outputs[c][cursor]=sample;
                ++cursor;
            }
        };
        for (auto event:midi) {
            renderTo(std::clamp(event.samplePosition,0,n));
            if (event.numBytes==3) engine.midi(event.data[0],event.data[1],event.data[2]);
        }
        renderTo(n);
        midi.clear();
        sagVisible.store(engine.glitchActive());
        published.store(engine.seconds());
        expiry.store(now+engine.seconds()+n/getSampleRate());
    }
    void getStateInformation(j::MemoryBlock& block) override {
        auto state=params.copyState();
        state.setProperty("chargeSeconds",secondsLeft(),nullptr);
        if (auto xml=state.createXml()) copyXmlToBinary(*xml,block);
    }
    void setStateInformation(const void* data,int bytes) override {
        auto xml=getXmlFromBinary(data,bytes);
        if (!xml || !xml->hasTagName("ZHEST")) return;
        double left=xml->getDoubleAttribute("chargeSeconds",180);
        if (!std::isfinite(left)) return;
        params.replaceState(j::ValueTree::fromXml(*xml));
        test.store(false); pad.store(false); charge.store(false);
        pending.store(std::clamp(left,0.,zhest::capacity));
    }
};

#include "Panel.h"

j::AudioProcessorEditor* Processor::createEditor() { return new Editor(*this); }
} // namespace

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processor(); }
