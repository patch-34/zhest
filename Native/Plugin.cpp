// ZHEST Native, macOS prototype 0.1.0
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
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
    std::atomic<bool> test{false},charge{false},pad{false};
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
        auto** outputs=audio.getArrayOfWritePointers();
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

class Editor final : public j::AudioProcessorEditor, private j::Timer {
    Processor& synth;
    std::array<j::Label,zhest::count> labels;
    std::array<j::ComboBox,zhest::count> menus;
    std::array<j::Slider,zhest::count> sliders;
    std::array<std::unique_ptr<APVTS::SliderAttachment>,zhest::count> sliderLinks;
    std::array<std::unique_ptr<APVTS::ComboBoxAttachment>,zhest::count> choiceLinks;
    j::TextButton preview{"Play note"}, glitchPad{"Hold for glitch"}, recharge{"Recharge"};
    static constexpr auto ink=0xfff3edd8u, lime=0xffcbe968u;
public:
    explicit Editor(Processor& p) : AudioProcessorEditor(p),synth(p) {
        setOpaque(true);
        setSize(706,462);
        constexpr int order[]{0,1,2,3,4,5,6,12,7,9,8,10,11,13,14,15};
        for (int k=0;k<zhest::count;++k) {
            const int i=order[k],x=19+(k/8)*344,y=83+(k%8)*38;
            const auto& spec=specs[i];
            auto& label=labels[i];
            addAndMakeVisible(label);
            label.setText(spec.name,j::dontSendNotification);
            label.setColour(j::Label::textColourId,j::Colour(ink));
            label.setBounds(x,y,105,29);
            if (*spec.options) {
                auto& menu=menus[i];
                menu.addItemList(j::StringArray::fromTokens(j::String(spec.options),"|",""),1);
                menu.setBounds(x+109,y,205,29);
                menu.setColour(j::ComboBox::backgroundColourId,j::Colour(0xff363c37));
                menu.setColour(j::ComboBox::outlineColourId,j::Colour(0xff50584f));
                menu.setTitle(spec.name);
                addAndMakeVisible(menu);
                choiceLinks[i]=std::make_unique<APVTS::ComboBoxAttachment>(p.params,spec.id,menu);
            } else {
                auto& slider=sliders[i];
                slider.setSliderStyle(j::Slider::LinearHorizontal);
                slider.setTextBoxStyle(j::Slider::TextBoxRight,false,75,26);
                slider.setTextValueSuffix(spec.unit);
                slider.setBounds(x+102,y,214,29);
                slider.setColour(j::Slider::thumbColourId,j::Colour(lime));
                slider.setColour(j::Slider::trackColourId,j::Colour(0xff9cab78));
                slider.setColour(j::Slider::textBoxOutlineColourId,j::Colour(0xff454c44));
                slider.setTitle(spec.name);
                addAndMakeVisible(slider);
                sliderLinks[i]=std::make_unique<APVTS::SliderAttachment>(p.params,spec.id,slider);
            }
        }
        for (auto* b : {&preview,&glitchPad,&recharge}) addAndMakeVisible(*b);
        preview.setBounds(22,405,160,36);
        glitchPad.setBounds(191,405,174,36);
        recharge.setBounds(525,405,159,36);
        preview.setColour(j::TextButton::buttonColourId,j::Colour(0xff414e40));
        glitchPad.setColour(j::TextButton::buttonColourId,j::Colour(0xffa63620));
        recharge.setColour(j::TextButton::buttonColourId,j::Colour(0xffefbd57));
        recharge.setColour(j::TextButton::textColourOffId,j::Colour(0xff211d11));
        preview.onClick=[this]{synth.test.store(true);};
        glitchPad.onStateChange=[this]{synth.pad.store(glitchPad.isDown());};
        recharge.onClick=[this]{synth.charge.store(true);};
        startTimerHz(12);
    }
    ~Editor() override {
        stopTimer();
        glitchPad.onStateChange=nullptr;
        synth.pad.store(false);
    }
    void timerCallback() override { repaint(340,0,366,74); }
    void paint(j::Graphics& g) override {
        g.fillAll(j::Colour(0xff222824));
        g.setColour(j::Colour(0xff161b18));
        g.fillRect(0,0,getWidth(),66);
        g.setColour(j::Colour(ink));
        g.setFont(j::FontOptions(30.f,j::Font::bold));
        g.drawText("ZHEST",22,0,122,66,j::Justification::centredLeft);
        g.setFont(15.f);
        g.setColour(j::Colour(0xffadb5a4));
        g.drawText("patch34   /   0.1.0",138,2,190,66,j::Justification::centredLeft);
        auto seconds=synth.secondsLeft();
        auto q=seconds/zhest::capacity;
        auto c=j::Colour(q<.3 ? 0xffff603a : q<.5 ? 0xfff4ae34 : lime);
        for (int k=0;k<20;++k) {
            int x=372+11*k;
            g.setColour(j::Colour(0xff384139)); g.fillRect(x,24,8,18);
            g.setColour(c); g.fillRect(x,24,int(std::ceil(8*std::clamp(q*20-k,0.,1.))),18);
        }
        int s=int(std::ceil(seconds));
        g.setColour(c);
        g.setFont(j::FontOptions(19.f,j::Font::bold));
        g.drawText(s==0 ? j::String("EMPTY") : j::String::formatted("%d:%02d",s/60,s%60),
                   591,0,90,66,j::Justification::centredRight);
    }
};
j::AudioProcessorEditor* Processor::createEditor() { return new Editor(*this); }
} // namespace

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processor(); }
