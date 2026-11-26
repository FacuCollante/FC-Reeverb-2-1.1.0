#include <juce_audio_processors/juce_audio_processors.h>
#include "ReverbEngine.h"
#include "Presets.h"
#include "Editor.h"

using APVTS = juce::AudioProcessorValueTreeState;

class FCReeverb2 : public juce::AudioProcessor {
public:
    FCReeverb2()
        : AudioProcessor(BusesProperties()
              .withInput("Input", juce::AudioChannelSet::stereo(), true)
              .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
          state(*this, nullptr, "FCReeverb2", layout()) {}

    static APVTS::ParameterLayout layout() {
        APVTS::ParameterLayout l;
        auto add = [&l](const char* id, const char* name, float lo, float hi, float def, float skewMid = 0.f) {
            juce::NormalisableRange<float> r(lo, hi);
            if (skewMid > 0.f) r.setSkewForCentre(skewMid);
            l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { id, 1 }, name, r, def));
        };
        add("lowcut",  "Corte graves (Hz)", 20, 2000, 80, 200);
        add("highcut", "Corte agudos (Hz)", 1000, 20000, 10000, 5000);
        add("predelay","Pre-delay (ms)", 0, 500, 20, 60);
        l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { "sync", 1 }, "Pre-delay al tempo", false));
        l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { "division", 1 }, "Division",
              juce::StringArray { "1/64", "1/32", "1/16", "1/8", "1/4" }, 2));
        add("size",    "Tamano (%)", 0, 100, 50);
        add("diff",    "Difusion (%)", 0, 100, 80);
        add("mod",     "Modulacion (%)", 0, 100, 20);
        add("rate",    "Velocidad mod (Hz)", 0.05f, 5, 0.6f, 0.8f);
        add("bass",    "Multiplicador graves (x)", 0.25f, 2.5f, 1, 1);
        add("cross",   "Cruce graves (Hz)", 50, 2000, 400, 400);
        add("decay",   "Decaimiento (s)", 0.1f, 20, 2, 3);
        add("damp",    "Amortiguacion (Hz, max = off)", 500, 20000, 7000, 4000);
        add("dry",     "Seco (%)", 0, 100, 100);
        add("early",   "Primeras reflexiones (%)", 0, 100, 30);
        add("wet",     "Reverb (%)", 0, 100, 30);
        add("width",   "Ancho estereo (%)", 0, 200, 100);
        l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { "side", 1 }, "Entrada Side", false));
        return l;
    }

    void prepareToPlay(double sr, int) override { engine.setParams(read()); engine.prepare(sr); }
    void releaseResources() override {}

    bool isBusesLayoutSupported(const BusesLayout& b) const override {
        return b.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
            && b.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
    }

    void processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer&) override {
        juce::ScopedNoDenormals noDenormals;
        engine.setParams(read());
        auto* l = buf.getWritePointer(0);
        auto* r = buf.getWritePointer(1);
        for (int i = 0; i < buf.getNumSamples(); ++i)
            engine.process(l[i], r[i], l[i], r[i]);
    }

    juce::AudioProcessorEditor* createEditor() override { return new fcr::FCReeverbEditor(*this, state); }
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "FC Reeverb 2"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 50.0; }

    // presets de fabrica (ver Presets.h)
    int getNumPrograms() override { return (int) fcr::presets().size(); }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram(int i) override {
        const auto& all = fcr::presets();
        if (i < 0 || i >= (int) all.size()) return;
        currentProgram = i;
        const auto& p = all[(size_t) i];
        setParam("lowcut", p.lowcut);   setParam("highcut", p.highcut);
        setParam("predelay", p.predelay);
        setParam("size", p.size);       setParam("diff", p.diff);
        setParam("mod", p.mod);         setParam("rate", p.rate);
        setParam("bass", p.bass);       setParam("cross", p.cross);
        setParam("decay", p.decay);     setParam("damp", p.damp);
        setParam("dry", p.dry);         setParam("early", p.early);
        setParam("wet", p.wet);         setParam("width", p.width);
        setParam("side", p.side ? 1.f : 0.f);
    }
    const juce::String getProgramName(int i) override {
        const auto& all = fcr::presets();
        return (i >= 0 && i < (int) all.size()) ? juce::String(all[(size_t) i].name) : juce::String();
    }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& d) override {
        if (auto xml = state.copyState().createXml()) copyXmlToBinary(*xml, d);
    }
    void setStateInformation(const void* d, int n) override {
        if (auto xml = getXmlFromBinary(d, n)) state.replaceState(juce::ValueTree::fromXml(*xml));
    }

private:
    float get(const char* id) const { return state.getRawParameterValue(id)->load(); }

    void setParam(const char* id, float v) {
        if (auto* p = state.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(v));
    }

    fcr::Params read() {
        fcr::Params p;
        p.lowCutHz = get("lowcut");   p.highCutHz = get("highcut");
        p.preDelayMs = get("predelay");
        if (get("sync") > 0.5f)
            if (auto* head = getPlayHead())
                if (auto pos = head->getPosition())
                    if (auto bpm = pos->getBpm(); bpm && *bpm > 0) {
                        const float beats = 0.0625f * (float) (1 << (int) get("division"));
                        p.preDelayMs = beats * 60000.f / (float) *bpm;
                    }
        p.size = get("size") / 100;   p.diffusion = get("diff") / 100;
        p.modDepth = get("mod") / 100; p.modRateHz = get("rate");
        p.bassMult = get("bass");     p.crossoverHz = get("cross");
        p.decaySec = get("decay");    p.dampHz = get("damp");
        p.dry = get("dry") / 100;     p.early = get("early") / 100;
        p.wet = get("wet") / 100;     p.width = get("width") / 100;
        p.useSide = get("side") > 0.5f;
        return p;
    }

    APVTS state;
    fcr::ReverbEngine engine;
    int currentProgram = 0;
};

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new FCReeverb2(); }
