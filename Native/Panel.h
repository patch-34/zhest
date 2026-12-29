// Logical coordinates and colours follow the 680 x 340 panel in ZHEST.jsfx.
// Included in Plugin.cpp after Processor. All interaction is on the message thread.
namespace z = zhest;
using Point = j::Point<float>;

enum Hit {
    none, waveform, arpeggio, bitDepth, releaseKnob, gainKnob, bendButton,
    audition, lid, recharge, caseName, firstRow
};
struct Row { int index; const char* name; const char* unit=""; };
constexpr Row rows[] {
    {z::wave,"WAVEFORM"}, {z::duty,"WIDTH"}, {z::poly,"VOICES"},
    {z::attack,"ATTACK"," ms"}, {z::decay,"DECAY"," ms"}, {z::sustain,"SUSTAIN"},
    {z::release,"RELEASE"," ms"}, {z::output,"OUTPUT"," dB"},
    {z::arp,"ARPEGGIO"}, {z::chord,"CHORD"}, {z::step,"STEP"," ms"},
    {z::vibrato,"VIBRATO"," cents"}, {z::rate,"RATE"," Hz"},
    {z::crush,"BITCRUSH"}, {z::bits,"BITS"}, {z::glitch,"MANUAL GLITCH","%"}
};
static_assert(std::size(rows)==z::count);
static Point rowAt(int i) { return {i<8 ? 52.f : 348.f,74.f+29.f*(i%8)}; }

static int locate(Point m,int panel,bool open) {
    const float x=m.x, y=m.y;
    auto rect=[&](float l,float t,float w,float h) {
        return x>=l && x<l+w && y>=t && y<t+h;
    };
    auto circle=[&](float cx,float cy,float r) {
        return (x-cx)*(x-cx)+(y-cy)*(y-cy)<r*r;
    };
    if (!rect(0,0,680,340)) return none;
    if (open) {
        if (rect(145,37,142,28)) return caseName;
        if (rect(511,35,117,31)) return lid;
        for (int i=0;i<z::count;++i) {
            auto pos=rowAt(i);
            if (rect(pos.x,pos.y,280,27)) return firstRow+i;
        }
        return none;
    }
    if (panel==0) {
        if (rect(144,131,53,56)) return waveform;
        if (rect(91,228,54,55)) return arpeggio;
        if (rect(197,228,54,55)) return bitDepth;
        if (circle(588,103,42)) return releaseKnob;
        if (circle(464,97,59)) return gainKnob;
        if (circle(544,258,39)) return bendButton;
        if (rect(405,162,222,49)) return audition;
        if (circle(347,273,22)) return recharge;
        if (x>601 && y>265 && x+y>925) return lid;
    } else if (panel==1) {
        if (circle(604,76,34)) return waveform;
        if (circle(604,163,34)) return arpeggio;
        if (circle(604,250,34)) return bitDepth;
        if (circle(185,239,44)) return releaseKnob;
        if (circle(113,112,88)) return gainKnob;
        if (circle(482,250,41)) return bendButton;
        if (rect(242,240,188,46)) return audition;
        if (circle(501,101,22)) return recharge;
        if (x>584 && y>277 && x+y>901) return lid;
    } else {
        if (rect(59,168,61,104)) return waveform;
        if (rect(120,168,57,104)) return arpeggio;
        if (rect(177,168,60,104)) return bitDepth;
        if (circle(448,82,31)) return releaseKnob;
        if (circle(528,221,61)) return gainKnob;
        if (circle(328,148,51)) return bendButton;
        if (rect(517,25,111,73)) return audition;
        if (circle(362,259,22)) return recharge;
        if (x>578 && y>246 && x+y>884) return lid;
    }
    return none;
}

struct PanelArt {
    j::Graphics& g;
    const z::Params& p;
    float q, blink;
    int hot, pressed;
    bool sag;
    static constexpr float pi=j::MathConstants<float>::pi;
    void colour(unsigned rgb,float alpha=1) {
        g.setColour(j::Colour(0xff000000u|rgb).withAlpha(alpha));
    }
    void box(float x,float y,float w,float h) { g.fillRect(x,y,w,h); }
    void disc(float x,float y,float r) { g.fillEllipse(x-r,y-r,2*r,2*r); }
    void line(float x,float y,float x2,float y2,float w=1) { g.drawLine(x,y,x2,y2,w); }
    void label(const j::String& s,int x,int y,unsigned rgb) {
        colour(rgb);
        g.drawText(s,x-70,y-11,140,22,j::Justification::centred,false);
    }
    void tape(const char* text,int x,int w) {
        colour(0x2c271a,.43f); box(x-w/2+1,42,w,22);
        colour(0x1f211f,.98f); box(x-w/2,40,w,22);
        colour(0x77756b,.8f); box(x-w/2,40,w,1);
        label(text,x,52,0x090b09); label(text,x,51,0xf6efd6);
    }
    void symbol(int id,float x,float y) {
        if (id==waveform) {
            colour(0x342e21);
            auto stroke=[&](float a,float b,float c,float d) { line(x+a,y+b,x+c,y+d,3); };
            switch (int(p[z::wave])) {
                case 0: stroke(-14,7,-8,7); stroke(-8,8,-8,-8); stroke(-8,-7,5,-7);
                        stroke(5,-8,5,8); stroke(5,7,14,7); break;
                case 1: stroke(-15,7,0,-8); stroke(0,-8,15,7); break;
                case 2: for (float u=-14;u<14;u+=3.5f)
                            stroke(u,std::sin(u*55)*8,u+3.5f,std::sin((u+3.5f)*55)*8);
                        break;
                default: stroke(-13,7,9,-8); stroke(9,-8,9,7);
            }
        } else if (id==arpeggio) {
            colour(0x372c1f);
            for (int i=0;i<3;++i) {
                int h=!p[z::arp] ? 0 : i==0 ? 7 : i==2 ? -7 :
                    p[z::chord]==1 ? 3 : p[z::chord]==0 ? -2 : -7;
                disc(x+(i-1)*10,y+h,2.8f);
            }
            if (p[z::arp] && p[z::chord]==2) disc(x,y+7,2.8f);
        } else {
            colour(0x372c1f);
            const float step=!p[z::crush] ? 0 : p[z::bits]>4 ? 3 : p[z::bits]>2 ? 6 : 12;
            float b=0;
            for (int i=0;i<=28;++i) {
                float a=-7*std::sin(i*pi/14);
                if (step>0) a=std::round(a/step)*step;
                if (step==12) a=i<14 ? -6 : 6;
                if (i>0) box(x-15+i,y+std::min(a,b)-1,2,std::abs(a-b)+2);
                b=a;
            }
        }
    }
    void notch(float x,float y,float r,double value) {
        const float a=float((value-.5)*1.5*pi);
        colour(0xe8ddbb,.86f);
        for (float d=0;d<r*.36f;d+=.5f) {
            float u=r*.91f-d;
            disc(x+u*std::sin(a),y-u*std::cos(a),std::max(.95f,r*.029f));
        }
    }
    void lamp(float x,float y,float r,unsigned rgb,float intensity) {
        colour(rgb,.067f*intensity);
        for (int k=5;k>=1;--k) disc(x,y,r*(1+.24f*k));
        colour(rgb,.76f*intensity); disc(x,y,r);
        colour(0xffe2aa,.78f*intensity); disc(x-r*.16f,y-r*.25f,.42f*r);
    }
    void button(int id,float x,float y,float r,float w=0,float h=0) {
        if (pressed==id || (id==bendButton && sag)) {
            colour(0x1e1208,.27f);
            if (r>0) disc(x,y,r); else box(x-w*.5f,y-h*.5f,w,h);
        }
        if (id<=bitDepth && (hot==id || pressed==id)) symbol(id,x,y);
        if (id==recharge && q<=0) lamp(x,y,6,0xff4a14,blink);
    }
    void hardware(int panel) {
        const double t=std::sqrt(p[z::release]/3000), v=(p[z::output]+48)/48;
        if (panel==0) {
            button(waveform,171,160,0,41,42); button(arpeggio,118,255,0,42,42);
            button(bitDepth,224,255,0,42,42);
            notch(594,102,31,t); notch(469,95,50,v);
            button(bendButton,544,258,33); button(recharge,347,273,10);
            if (q>0) lamp(345.5f,209.5f,9,0xff270d,q<.3f ? blink : .2f+.76f*q);
        } else if (panel==1) {
            button(waveform,604,76,24); button(arpeggio,604,163,24); button(bitDepth,604,250,24);
            notch(184,238,34,t); notch(110,110,64,v);
            button(bendButton,483,250,34); button(recharge,501,100,11);
            // The red sector ends at 30% on the original salvaged scale.
            float u=q<.3f ? -.52f+.225f*q/.3f : -.295f+.794f*(q-.3f)/.7f;
            float x1=350+std::tan(u)*92, x2=350+std::sin(u)*149, y2=226-std::cos(u)*149;
            colour(0x533518,.32f); line(x1+1,134,x2+1,y2);
            colour(0x321506,.99f); line(x1,134,x2,y2); line(x1-.6f,134,x2-.6f,y2);
        } else {
            button(waveform,90,218,0,55,96); button(arpeggio,148,218,0,52,96);
            button(bitDepth,207,218,0,54,96);
            notch(449,78,20,t); notch(530,221,47,v);
            button(bendButton,328,148,41); button(recharge,362,259,12);
            unsigned c=q<.3f ? 0xff4721 : q<.5f ? 0xffb351 : 0xc7df72;
            for (int i=0;i<10;++i) {
                float x=83+14.5f*i, u=std::clamp(q*10-i,0.f,1.f);
                colour(0xb1d67c,.055f); box(x,72,11,15);
                if (u>0) {
                    colour(c,.12f); box(x-1,71,13*u,17);
                    colour(c,.78f); box(x,72,11*u,15);
                    colour(0xfff1bc,.18f); box(x,72,11*u,2);
                }
            }
        }
    }
    void cell() {
        colour(0xf1e8b8,.8f); box(316,35,181,34);
        colour(0x493f2f); box(316,33,181,34);
        colour(0x968f78); box(317,34,179,32);
        colour(0x161913); box(319,36,175,28);
        colour(0x46463b); box(482,45,5,10);
        colour(0x858374); box(325,40,157,20);
        colour(0x0d110e); box(326,41,155,18);
        unsigned c=q<.3f ? 0xff4321 : q<.5f ? 0xf4ae34 : 0xcbe968;
        for (int i=0;i<10;++i) {
            float x=329+15*i, u=std::clamp(q*10-i,0.f,1.f);
            colour(0x2b3026); box(x,44,13,12);
            if (u>0) {
                float w=std::max(1.f,std::round(13*u));
                colour(c,.12f); box(x-2,42,w+4,16);
                colour(c,.92f); box(x,44,w,12);
                colour(0xfff7d1,.35f); box(x,45,w,2);
            }
        }
        colour(0xf8f2db,.075f); box(321,37,171,11);
        colour(0xebe5ce,.22f); box(320,63,173,1);
    }
    void underside(int panel) {
        colour(0x20190e,.45f); box(39,33,610,284);
        colour(0xede1be,.97f); box(35,28,610,284);
        g.setFont(j::FontOptions("Arial",15.f,j::Font::bold));
        label("CASE",94,51,0x382f25);
        tape(panel==0 ? "BOARD" : panel==1 ? "RADIO" : "TAPE",216,138);
        cell(); tape("CLOSE",568,102);
        for (int i=0;i<z::count;++i) {
            const auto pos=rowAt(i);
            const auto& row=rows[i];
            int x=int(pos.x), y=int(pos.y), k=row.index;
            const auto& spec=specs[k];
            const auto value=p[k];
            colour(0x352c1a,hot==firstRow+i || pressed==firstRow+i ? .14f : .035f);
            box(x,y,280,25);
            j::String rendered;
            if (*spec.options) {
                rendered=j::StringArray::fromTokens(j::String(spec.options),"|","")[int(value)].toUpperCase();
            } else {
                colour(0xad3621,.75f); box(x,y+24,float(280*(value-spec.lo)/(spec.hi-spec.lo)),2);
                int decimals=spec.step==1 ? 0 : spec.step==.01f ? 2 : 1;
                rendered=j::String(value,decimals)+row.unit;
            }
            label(row.name,x+77,y+12,0x302b23);
            label(rendered,x+220,y+12,0x872719);
        }
    }
};

class Editor final : public j::AudioProcessorEditor, private j::Timer {
    Processor& synth;
    std::array<j::Image,3> images;
    std::array<j::RangedAudioParameter*,z::count+1> controls{};
    z::Params previous{};
    int previousCase=-1, hot=none, pressed=none, gesture=-1;
    bool open=false, previousSag=false;
    Point origin{}, cursor{-1,-1};
    double initial=0;
    static constexpr int caseIndex=z::count;

    float zoom() const { return std::max(.01f,std::min(getWidth()/680.f,getHeight()/340.f)); }
    Point offset() const {
        return {(getWidth()-680*zoom())*.5f,(getHeight()-340*zoom())*.5f};
    }
    Point logical(const j::MouseEvent& e) const { return (e.position-offset())/zoom(); }
    double read(int id) const {
        auto* param=controls[id];
        return param->convertFrom0to1(param->getValue());
    }
    int panel() const { return std::clamp(int(std::lround(read(caseIndex))),0,2); }
    z::Params snapshot() const {
        z::Params p{};
        for (int k=0;k<z::count;++k) p[k]=read(k);
        return p;
    }
    void change(int id,double value) {
        auto* param=controls[id];
        const float norm=param->convertTo0to1(float(value));
        if (norm==param->getValue()) return;
        if (id!=gesture) param->beginChangeGesture();
        param->setValueNotifyingHost(norm);
        if (id!=gesture) param->endChangeGesture();
    }
    void begin(int id,double value) {
        initial=value;
        gesture=id;
        controls[id]->beginChangeGesture();
    }
    void finish() {
        if (gesture>=0) controls[gesture]->endChangeGesture();
        gesture=-1;
        if (pressed==bendButton) synth.pad.store(false);
        pressed=none;
    }
    void hover(Point pos) {
        cursor=pos;
        const int id=locate(cursor,panel(),open);
        if (hot!=id) { hot=id; repaint(); }
    }
    void dirty(float x,float y,float w,float h) {
        auto r=j::Rectangle<float>(x,y,w,h)*zoom();
        repaint(r.translated(offset().x,offset().y).getSmallestIntegerContainer().expanded(2));
    }
    void timerCallback() override {
        int skin=panel();
        auto p=snapshot();
        bool sag=synth.sagVisible.load();
        if (pressed!=none && !j::ModifierKeys::getCurrentModifiersRealtime().isLeftButtonDown())
            finish();
        if (skin!=previousCase || p!=previous || sag!=previousSag) {
            previousCase=skin; previous=p; previousSag=sag;
            hover(cursor);
            repaint();
        } else if (open) dirty(312,30,192,42);
        else if (skin==0) dirty(320,185,52,113);
        else if (skin==1) dirty(271,68,246,73);
        else {
            dirty(78,66,150,28);
            if (synth.secondsLeft()<=0) dirty(345,242,34,34);
        }
    }
public:
    explicit Editor(Processor& proc) : AudioProcessorEditor(proc),synth(proc) {
        for (int k=0;k<z::count;++k) controls[k]=synth.params.getParameter(specs[k].id);
        controls[caseIndex]=synth.params.getParameter("case");
        images={ j::ImageCache::getFromMemory(BinaryData::board_png,BinaryData::board_pngSize),
                 j::ImageCache::getFromMemory(BinaryData::radio_png,BinaryData::radio_pngSize),
                 j::ImageCache::getFromMemory(BinaryData::deck_png,BinaryData::deck_pngSize) };
        setOpaque(true);
        setSize(680,340);
        // The folded corner belongs to the instrument. No JUCE resize handle here.
        setResizable(true,false);
        setResizeLimits(510,255,1700,850);
        if (auto* limits=getConstrainer()) limits->setFixedAspectRatio(2.);
        startTimerHz(25);
    }
    ~Editor() override { stopTimer(); finish(); }
    void visibilityChanged() override {
        j::AudioProcessorEditor::visibilityChanged();
        if (!isShowing()) finish();
    }
    void paint(j::Graphics& g) override {
        const int skin=panel();
        const auto p=snapshot();
        const float q=float(std::clamp(synth.secondsLeft()/z::capacity,0.,1.));
        g.fillAll(j::Colour(0xff141615));
        g.addTransform(j::AffineTransform::scale(zoom()).translated(offset().x,offset().y));
        g.setImageResamplingQuality(j::Graphics::highResamplingQuality);
        g.drawImage(images[skin],j::Rectangle<float>(0,0,680,340),j::RectanglePlacement::stretchToFit);
        PanelArt art{g,p,q,float(.60+.40*std::sin(7*nowSeconds())),hot,pressed,synth.sagVisible.load()};
        if (open) art.underside(skin); else art.hardware(skin);
    }
    void mouseMove(const j::MouseEvent& e) override { hover(logical(e)); }
    void mouseEnter(const j::MouseEvent& e) override { hover(logical(e)); }
    void mouseExit(const j::MouseEvent&) override { hover({-1,-1}); }
    void mouseDown(const j::MouseEvent& e) override {
        if (!e.mods.isLeftButtonDown()) return;
        finish();
        origin=logical(e); hover(origin);
        pressed=hot;
        switch (pressed) {
            case lid: open=!open; pressed=none; break;
            case caseName: change(caseIndex,(panel()+1)%3); break;
            case waveform: change(z::wave,(int(read(z::wave))+1)%4); break;
            case arpeggio:
                if (!read(z::arp)) { change(z::chord,1); change(z::arp,1); }
                else if (read(z::chord)==1) change(z::chord,0);
                else if (read(z::chord)==0) change(z::chord,2);
                else change(z::arp,0);
                break;
            case bitDepth:
                if (!read(z::crush)) { change(z::bits,8); change(z::crush,1); }
                else if (read(z::bits)>4) change(z::bits,4);
                else if (read(z::bits)>2) change(z::bits,2);
                else change(z::crush,0);
                break;
            case releaseKnob: begin(z::release,std::sqrt(read(z::release)/3000)); break;
            case gainKnob: begin(z::output,(read(z::output)+48)/48); break;
            case bendButton: synth.pad.store(true); break;
            case audition: if (synth.secondsLeft()>0) synth.test.store(true); break;
            case recharge:
#ifdef ZHEST_DYING_VOICES
                synth.charge.store(e.mods.isShiftDown()?18:e.mods.isAltDown()?54:180);
#else
                synth.charge.store(180);
#endif
                break;
            default:
                if (pressed>=firstRow) {
                    int k=rows[pressed-firstRow].index;
                    if (*specs[k].options) change(k,read(k)>=specs[k].hi ? 0 : read(k)+1);
                    else begin(k,read(k));
                }
        }
        hover(origin);
        repaint();
    }
    void mouseDrag(const j::MouseEvent& e) override {
        if (gesture<0) return;
        const bool fine=e.mods.isShiftDown();
        const auto d=logical(e)-origin;
        if (pressed==releaseKnob || pressed==gainKnob) {
            double f=std::clamp(initial-d.y/(fine ? 850. : 155.),0.,1.);
            change(gesture,pressed==releaseKnob ? f*f*3000 : f*48-48);
        } else {
            auto& s=specs[gesture];
            change(gesture,initial+(d.x-d.y)*(s.hi-s.lo)/(fine ? 1400. : 220.));
        }
        repaint();
    }
    void mouseUp(const j::MouseEvent& e) override {
        finish(); hover(logical(e)); repaint();
    }
    void mouseWheelMove(const j::MouseEvent& e,const j::MouseWheelDetails& wheel) override {
        if (gesture>=0 || wheel.deltaY==0 || wheel.isInertial) return;
        hover(logical(e));
        int d=wheel.deltaY>0 ? 1 : -1;
        if (hot==waveform) {
            change(z::wave,0); change(z::duty,(int(read(z::duty))+4+d)%4);
        } else if (hot==releaseKnob) change(z::release,read(z::release)+10*d);
        else if (hot==gainKnob) change(z::output,read(z::output)+.5*d);
        else if (hot>=firstRow) {
            int k=rows[hot-firstRow].index;
            change(k,read(k)+d*specs[k].step);
        }
        repaint();
    }
};
