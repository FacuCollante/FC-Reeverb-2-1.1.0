// FC Reeverb 2: interfaz grafica (gris oscuro + amarillo) basada en el diseno de referencia.
// Cilindro animado, perillas/faders con relieve, logo, selector de presets y selector de tamano.
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

namespace fcr {

using APVTS = juce::AudioProcessorValueTreeState;

inline juce::Colour accent() { return juce::Colour(0xffffd400); }

// Tamano base (100 %) y proporcion del diseno original de 2170 x 725
constexpr int   kBaseW  = 1085;
constexpr float kDesignW = 2170.f, kDesignH = 725.f;

// ---------------------------------------------------------------- estilo
struct FCLook : juce::LookAndFeel_V4 {
    FCLook() {
        setColour(juce::ComboBox::textColourId, juce::Colour(0xffd0d1d3));
        setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff1d1e20));
        setColour(juce::PopupMenu::textColourId, juce::Colour(0xffe0e0e0));
        setColour(juce::PopupMenu::highlightedBackgroundColourId, accent());
        setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::black);
        setColour(juce::TextButton::textColourOffId, accent());
        setColour(juce::TextButton::textColourOnId, accent());
        setColour(juce::BubbleComponent::backgroundColourId, juce::Colour(0xff17181a));
        setColour(juce::BubbleComponent::outlineColourId, accent());
        setColour(juce::TooltipWindow::textColourId, juce::Colours::white);
    }

    // ---- perillas: anillo oscuro, arco amarillo con brillo, tapa metalica y punto blanco
    void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos,
                          float a0, float a1, juce::Slider& s) override {
        auto b = juce::Rectangle<float>((float) x, (float) y, (float) w, (float) h).reduced(2.f);
        const float r = std::min(b.getWidth(), b.getHeight()) * 0.5f;
        const auto c = b.getCentre();
        const float angle = a0 + pos * (a1 - a0);
        const bool hot = s.isMouseOverOrDragging();

        // sombra proyectada
        g.setColour(juce::Colour(0x70000000));
        g.fillEllipse(c.x - r, c.y - r + r * 0.07f, 2 * r, 2 * r);

        // anillo exterior negro con borde brillante arriba
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff2c2d2f), c.x, c.y - r,
                                               juce::Colour(0xff050606), c.x, c.y + r, false));
        g.fillEllipse(c.x - r, c.y - r, 2 * r, 2 * r);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0x80ffffff), c.x, c.y - r,
                                               juce::Colour(0x00ffffff), c.x, c.y + r * 0.1f, false));
        g.drawEllipse(c.x - r + 0.8f, c.y - r + 0.8f, 2 * r - 1.6f, 2 * r - 1.6f, 1.6f);

        // pista + arco de valor
        const float ar = r * 0.885f, th = r * 0.085f;
        juce::Path track;
        track.addCentredArc(c.x, c.y, ar, ar, 0.f, a0, a1, true);
        g.setColour(juce::Colour(0xff222325));
        g.strokePath(track, juce::PathStrokeType(th, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
        if (pos > 0.003f) {
            juce::Path arc;
            arc.addCentredArc(c.x, c.y, ar, ar, 0.f, a0, angle, true);
            g.setColour(accent().withAlpha(hot ? 0.38f : 0.22f));
            g.strokePath(arc, juce::PathStrokeType(th * 2.6f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
            g.setColour(accent());
            g.strokePath(arc, juce::PathStrokeType(th, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
        }

        // tapa
        const float br = r * 0.77f;
        g.setColour(juce::Colour(0x90000000));
        g.fillEllipse(c.x - br, c.y - br + br * 0.08f, 2 * br, 2 * br);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff6f7174), c.x - br * 0.3f, c.y - br,
                                               juce::Colour(0xff1e1f21), c.x + br * 0.3f, c.y + br, false));
        g.fillEllipse(c.x - br, c.y - br, 2 * br, 2 * br);

        const float fr = br * 0.88f;           // cara superior mate
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff55575a), c.x, c.y - fr * 0.4f,
                                               juce::Colour(0xff28292b), c.x, c.y + fr, true));
        g.fillEllipse(c.x - fr, c.y - fr, 2 * fr, 2 * fr);

        g.setGradientFill(juce::ColourGradient(juce::Colour(0xb0ffffff), c.x, c.y - br,
                                               juce::Colour(0x00ffffff), c.x, c.y + br * 0.2f, false));
        g.drawEllipse(c.x - br + 0.8f, c.y - br + 0.8f, 2 * br - 1.6f, 2 * br - 1.6f, 1.6f);

        // punto indicador
        const float dr = std::max(1.6f, r * 0.045f);
        const float dx = c.x + br * 0.70f * std::sin(angle);
        const float dy = c.y - br * 0.70f * std::cos(angle);
        g.setColour(juce::Colour(0x80000000));
        g.fillEllipse(dx - dr, dy - dr + dr * 0.5f, 2 * dr, 2 * dr);
        g.setColour(juce::Colours::white);
        g.fillEllipse(dx - dr, dy - dr, 2 * dr, 2 * dr);
    }

    int getSliderThumbRadius(juce::Slider& s) override {
        return s.isVertical() ? (int) ((float) s.getWidth() * 0.51f) : 7;
    }

    // ---- faders verticales: ranura oscura, relleno amarillo, regla lateral y mango negro con relieve
    void drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                          juce::Slider::SliderStyle style, juce::Slider& s) override {
        if (style != juce::Slider::LinearVertical) {
            LookAndFeel_V4::drawLinearSlider(g, x, y, w, h, pos, 0, 0, style, s);
            return;
        }
        const float cx = (float) x + (float) w * 0.5f;
        const float top = 6.f, bottom = (float) s.getHeight() - 6.f;   // ranura completa
        const float tw = (float) w * 0.095f;

        // regla lateral
        for (int i = 0; i <= 10; ++i) {
            const float yy = top + 4.f + (float) i * (bottom - top - 8.f) / 10.f;
            const float len = (i % 5 == 0) ? 0.58f : 0.42f;
            g.setColour(juce::Colour(i % 5 == 0 ? 0x44ffffff : 0x28ffffff));
            g.drawLine(cx - (float) w * len, yy, cx + (float) w * len, yy, 1.f);
        }

        // ranura
        juce::Rectangle<float> slot(cx - tw, top, tw * 2, bottom - top);
        g.setColour(juce::Colour(0xff0e0f10));
        g.fillRoundedRectangle(slot, tw);
        g.setColour(juce::Colour(0x30ffffff));
        g.drawRoundedRectangle(slot.translated(0.f, 0.8f), tw, 1.f);

        // relleno amarillo (de abajo hasta el mango)
        const float fw = tw * 1.15f;
        g.setColour(accent().withAlpha(0.2f));
        g.fillRoundedRectangle(cx - fw * 1.1f, pos, fw * 2.2f, bottom - 2.f - pos, fw);
        g.setColour(accent());
        g.fillRoundedRectangle(cx - fw * 0.5f, pos, fw, bottom - 2.f - pos, fw * 0.5f);

        // mango
        const float thw = (float) w * 0.60f, thh = thw * 1.7f;
        juce::Rectangle<float> th(cx - thw * 0.5f, pos - thh * 0.5f, thw, thh);
        g.setColour(juce::Colour(0x90000000));
        g.fillRoundedRectangle(th.translated(0.f, thh * 0.06f).expanded(1.f), 5.f);
        juce::ColourGradient gr(juce::Colour(0xff626366), 0.f, th.getY(),
                                juce::Colour(0xff0a0b0c), 0.f, th.getBottom(), false);
        gr.addColour(0.18, juce::Colour(0xff2b2c2e));
        gr.addColour(0.50, juce::Colour(0xff161718));
        g.setGradientFill(gr);
        g.fillRoundedRectangle(th, 5.f);
        g.setColour(juce::Colour(0x70ffffff));
        g.drawRoundedRectangle(th.reduced(0.7f), 5.f, 1.3f);
        // estrias
        for (int i = -1; i <= 1; ++i) {
            const float ly = th.getCentreY() + (float) i * thh * 0.09f;
            g.setColour(i == 0 ? juce::Colour(0xaaffffff) : juce::Colour(0x33ffffff));
            g.drawLine(th.getX() + 6.f, ly, th.getRight() - 6.f, ly, i == 0 ? 2.f : 1.f);
        }
    }

    // ---- interruptor Mid/Side y LED de tempo
    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& b, bool, bool) override {
        auto r = b.getLocalBounds().toFloat();
        const bool on = b.getToggleState();
        if (b.getComponentID() == "ms") {
            const float w = r.getWidth();
            g.setColour(juce::Colour(0xff0a0b0c));
            g.fillRoundedRectangle(r, w * 0.5f);
            g.setColour(juce::Colour(0x35ffffff));
            g.drawRoundedRectangle(r.reduced(0.7f), w * 0.5f, 1.2f);
            const float d = w * 0.78f, m = (w - d) * 0.5f;
            const float ty = on ? r.getBottom() - d - m : r.getY() + m;
            g.setColour(accent().withAlpha(0.22f));
            g.fillEllipse(r.getX() + m - d * 0.2f, ty - d * 0.2f, d * 1.4f, d * 1.4f);
            g.setGradientFill(juce::ColourGradient(juce::Colour(0xffffe95a), 0.f, ty,
                                                   juce::Colour(0xffe6b800), 0.f, ty + d, false));
            g.fillEllipse(r.getX() + m, ty, d, d);
        } else {
            const float d = std::min(r.getWidth(), r.getHeight());
            const auto c = r.getCentre();
            g.setGradientFill(juce::ColourGradient(juce::Colour(0xff222325), c.x, c.y - d * 0.5f,
                                                   juce::Colour(0xff0a0b0c), c.x, c.y + d * 0.5f, false));
            g.fillEllipse(c.x - d * 0.5f, c.y - d * 0.5f, d, d);
            g.setGradientFill(juce::ColourGradient(juce::Colour(0x70ffffff), c.x, c.y - d * 0.5f,
                                                   juce::Colour(0x00ffffff), c.x, c.y + d * 0.2f, false));
            g.drawEllipse(c.x - d * 0.5f + 0.8f, c.y - d * 0.5f + 0.8f, d - 1.6f, d - 1.6f, 1.4f);
            const float i = d * 0.34f;
            if (on) {
                g.setColour(accent().withAlpha(0.3f));
                g.fillEllipse(c.x - i * 1.6f, c.y - i * 1.6f, i * 3.2f, i * 3.2f);
                g.setColour(accent());
            } else {
                g.setGradientFill(juce::ColourGradient(juce::Colour(0xffe0e0e0), c.x, c.y - i,
                                                       juce::Colour(0xff6c6d70), c.x, c.y + i, false));
            }
            g.fillEllipse(c.x - i, c.y - i, 2 * i, 2 * i);
        }
    }

    // ---- selectores planos y oscuros (presets / tamano)
    void drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&) override {
        auto r = juce::Rectangle<float>(0.f, 0.f, (float) w, (float) h).reduced(0.5f);
        g.setColour(juce::Colour(0xff151617));
        g.fillRoundedRectangle(r, r.getHeight() * 0.3f);
        g.setColour(juce::Colour(0xff55565a));
        g.drawRoundedRectangle(r, r.getHeight() * 0.3f, 1.f);
        const float s = (float) h * 0.14f, ax = (float) w - (float) h * 0.55f, ay = (float) h * 0.5f;
        juce::Path p;
        p.addTriangle(ax - s, ay - s * 0.6f, ax + s, ay - s * 0.6f, ax, ay + s * 0.9f);
        g.setColour(accent());
        g.fillPath(p);
    }
    juce::Font getComboBoxFont(juce::ComboBox& b) override {
        return juce::Font(juce::FontOptions((float) b.getHeight() * 0.5f));
    }
    void drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&, bool hi, bool down) override {
        auto r = b.getLocalBounds().toFloat().reduced(0.5f);
        g.setColour(down ? juce::Colour(0xff2c2d2f) : hi ? juce::Colour(0xff222326) : juce::Colour(0xff151617));
        g.fillRoundedRectangle(r, r.getHeight() * 0.3f);
        g.setColour(juce::Colour(0xff55565a));
        g.drawRoundedRectangle(r, r.getHeight() * 0.3f, 1.f);
    }
    juce::Font getTextButtonFont(juce::TextButton&, int h) override {
        return juce::Font(juce::FontOptions((float) h * 0.5f, juce::Font::bold));
    }
};

// ---------------------------------------------------------------- cilindro animado
class CylinderView : public juce::Component, private juce::Timer {
public:
    explicit CylinderView(APVTS& s) : st(s) { startTimerHz(30); }

    void paint(juce::Graphics& g) override {
        auto v = [this](const char* id) { return st.getRawParameterValue(id)->load(); };
        const float size = v("size") / 100.f, mod = v("mod") / 100.f, diff = v("diff") / 100.f;
        const float glow = 0.55f + 0.45f * std::min(1.f, v("decay") / 8.f);

        const auto b = getLocalBounds().toFloat();
        const float u = b.getWidth() / 620.f;
        const float cx = b.getCentreX(), cy = b.getCentreY();
        const float rt = b.getWidth() * (0.25f + 0.12f * size);
        const float rb = rt * 0.78f;
        const float h = b.getHeight() * (0.50f + 0.14f * size);
        const float yt = cy - h * 0.5f, yb = cy + h * 0.5f;
        const float k = 0.40f;                       // perspectiva de las elipses
        const float pi = juce::MathConstants<float>::pi, twoPi = juce::MathConstants<float>::twoPi;

        // resplandor ambiente
        g.setGradientFill(juce::ColourGradient(accent().withAlpha(0.07f * glow), cx, cy,
                                               accent().withAlpha(0.f), cx + b.getWidth() * 0.5f, cy, true));
        g.fillRect(b);

        // fondo oscuro dentro de la base
        g.setColour(juce::Colours::black.withAlpha(0.20f));
        g.fillEllipse(cx - rb, yb - rb * k, 2 * rb, 2 * rb * k);

        // anillos: mitad trasera (tenue) y mitad delantera (brillante)
        juce::Path front, back;
        auto ring = [&](float y, float rx) {
            back.addCentredArc(cx, y, rx, rx * k, 0.f, pi * 1.5f, pi * 2.5f, true);
            front.addCentredArc(cx, y, rx, rx * k, 0.f, pi * 0.5f, pi * 1.5f, true);
        };
        ring(yt, rt);
        ring(yt + h * 0.10f + (yb - yt) * 0.30f, rt * 0.93f);
        ring(yb, rb);

        // lineas verticales
        const int n = 16 + (int) (diff * 16.f);
        for (int i = 0; i < n; ++i) {
            const float a = (float) i / (float) n * twoPi + phase;
            const float wob = 1.f + mod * 0.07f * std::sin(3.f * a + phase * 4.f);
            auto& dst = std::cos(a) > 0.f ? front : back;
            dst.startNewSubPath(cx + rt * wob * std::sin(a), yt + rt * k * std::cos(a));
            dst.lineTo(cx + rb * wob * std::sin(a), yb + rb * k * std::cos(a));
        }

        auto stroke = [&](const juce::Path& p, float a) {
            g.setColour(accent().withAlpha(0.07f * glow * a));
            g.strokePath(p, juce::PathStrokeType(18.f * u));
            g.setColour(accent().withAlpha(0.16f * glow * a));
            g.strokePath(p, juce::PathStrokeType(9.f * u));
            g.setColour(accent().withAlpha(0.34f * glow * a));
            g.strokePath(p, juce::PathStrokeType(4.5f * u));
            g.setColour(juce::Colour(0xfffff4b8).withAlpha(a));
            g.strokePath(p, juce::PathStrokeType(2.2f * u));
        };
        stroke(back, 0.45f);
        stroke(front, 1.f);
    }

private:
    void timerCallback() override {
        phase += 0.004f + 0.012f * st.getRawParameterValue("rate")->load();
        if (phase > juce::MathConstants<float>::twoPi) phase -= juce::MathConstants<float>::twoPi;
        repaint();
    }
    APVTS& st;
    float phase = 0.f;
};

// ---------------------------------------------------------------- editor
class FCReeverbEditor : public juce::AudioProcessorEditor {
public:
    FCReeverbEditor(juce::AudioProcessor& proc, APVTS& state)
        : juce::AudioProcessorEditor(proc), owner(proc), cylinder(state) {
        setLookAndFeel(&look);
        addAndMakeVisible(cylinder);

        // perillas (centro x, centro y, diametro, y de la etiqueta) en coordenadas de la imagen de 2170 x 725
        knob(state, "highcut", "H.CUT", 770, 293, 150, 392);
        knob(state, "lowcut",  "L.CUT", 770, 500, 150, 610);
        knob(state, "predelay","DELAY", 998,  92, 150, 188);
        knob(state, "size",    "SIZE", 1002, 293, 150, 392);
        knob(state, "mod",     "MOD",  1202, 293, 150, 392);
        knob(state, "diff",    "DIFF", 1000, 500, 150, 610);
        knob(state, "rate",    "SPEED",1200, 500, 150, 610);
        knob(state, "bass",    "BASS", 1430,  92, 150, 188);
        knob(state, "decay",   "DEC",  1623,  92, 150, 188);
        knob(state, "cross",   "CROSS",1430, 293, 150, 392);
        knob(state, "damp",    "DAMP", 1623, 293, 150, 392);
        knob(state, "width",   "SEP",  1990, 505, 150, 610);
        fader(state, "dry",   "DRY", 1825, 190, 90, 320, 392);
        fader(state, "early", "ER",  1953, 190, 90, 320, 392);
        fader(state, "wet",   "WET", 2083, 190, 90, 320, 392);
        for (auto& c : ctls) {
            c->s.setPopupDisplayEnabled(true, true, this);
            addAndMakeVisible(c->s);
        }

        ms.setComponentID("ms");
        addAndMakeVisible(ms);
        msAtt = std::make_unique<APVTS::ButtonAttachment>(state, "side", ms);
        ms.onStateChange = [this] { repaint(); };

        led.setComponentID("led");
        addAndMakeVisible(led);
        ledAtt = std::make_unique<APVTS::ButtonAttachment>(state, "sync", led);
        led.onStateChange = [this] { division.setVisible(led.getToggleState()); repaint(); };

        // la division de tempo reemplaza a la etiqueta "TEMPO" cuando el sync esta activo
        for (auto* t : { "1/64", "1/32", "1/16", "1/8", "1/4" }) division.addItem(t, division.getNumItems() + 1);
        division.setJustificationType(juce::Justification::centred);
        addChildComponent(division);
        divAtt = std::make_unique<APVTS::ComboBoxAttachment>(state, "division", division);
        division.setVisible(led.getToggleState());

        // presets
        for (int i = 0; i < owner.getNumPrograms(); ++i)
            presetBox.addItem(owner.getProgramName(i), i + 1);
        presetBox.setSelectedId(owner.getCurrentProgram() + 1, juce::dontSendNotification);
        presetBox.setJustificationType(juce::Justification::centred);
        presetBox.onChange = [this] {
            const int id = presetBox.getSelectedId();
            if (id > 0) owner.setCurrentProgram(id - 1);
        };
        addAndMakeVisible(presetBox);
        prev.setButtonText("<");
        next.setButtonText(">");
        prev.onClick = [this] { stepPreset(-1); };
        next.onClick = [this] { stepPreset(+1); };
        addAndMakeVisible(prev);
        addAndMakeVisible(next);

        // selector de tamano de la ventana
        sizeBtn.onClick = [this] { showSizeMenu(); };
        addAndMakeVisible(sizeBtn);

        setResizable(true, true);                         // tambien se puede arrastrar la esquina inferior derecha
        setResizeLimits(540, 180, 2170, 725);
        getConstrainer()->setFixedAspectRatio((double) kDesignW / (double) kDesignH);
        setSize(kBaseW, juce::roundToInt(kBaseW * kDesignH / kDesignW));
    }

    ~FCReeverbEditor() override { setLookAndFeel(nullptr); }

    void paint(juce::Graphics& g) override {
        const float sc = (float) getWidth() / kDesignW;
        auto S = [sc](float v) { return v * sc; };
        const float line = std::max(1.f, S(2.f));

        g.fillAll(juce::Colour(0xff151617));

        // paneles
        static const float edges[4][2] = { { 5, 650 }, { 657, 884 }, { 890, 1312 }, { 1318, 2165 } };
        for (int i = 0; i < 4; ++i) {
            juce::Rectangle<float> r(S(edges[i][0]), S(5), S(edges[i][1] - edges[i][0]), S(705));
            g.setGradientFill(juce::ColourGradient(juce::Colour(i == 0 ? 0xff4d4e50 : 0xff555658), 0.f, r.getY(),
                                                   juce::Colour(i == 0 ? 0xff3e3f41 : 0xff39393b), 0.f, r.getBottom(), false));
            g.fillRect(r);
            g.setColour(juce::Colour(0x1affffff));                    // luz superior
            g.fillRect(r.withHeight(std::max(1.f, S(3.f))));
            g.setColour(juce::Colour(0x55000000));                    // borde interior oscuro
            g.drawRect(r, line);
        }
        {   // vineta del panel del cilindro
            juce::Rectangle<float> r(S(5), S(5), S(645), S(705));
            g.setGradientFill(juce::ColourGradient(juce::Colour(0x00000000), r.getCentreX(), r.getCentreY(),
                                                   juce::Colour(0x45000000), r.getX(), r.getY(), true));
            g.fillRect(r);
        }
        // linea divisoria entre el bloque del cuerpo y el bloque Dry/ER/Wet
        g.setColour(juce::Colour(0xff1b1c1d));
        g.fillRect(S(1743), S(5), S(5), S(530));
        g.setColour(juce::Colour(0x18ffffff));
        g.fillRect(S(1748), S(5), std::max(1.f, S(1.5f)), S(530));

        // cable DELAY -> TEMPO
        const bool sync = led.getToggleState();
        juce::Path wire;
        wire.startNewSubPath(S(1070), S(63));
        wire.lineTo(S(1190), S(63));
        wire.lineTo(S(1190), S(98));
        g.setColour(sync ? accent().withAlpha(0.85f) : juce::Colour(0xff6b6c6f));
        g.strokePath(wire, juce::PathStrokeType(std::max(1.2f, S(2.6f))));

        // etiquetas
        auto label = [&](const juce::String& t, float cx, float cy) {
            const juce::Rectangle<float> r((cx - 110) * sc, (cy - 28) * sc, 220 * sc, 56 * sc);
            g.setFont(juce::Font(juce::FontOptions(40.f * sc, juce::Font::bold)));
            g.setColour(juce::Colour(0x90000000));
            g.drawText(t, r.translated(0.f, S(2.f)), juce::Justification::centred);
            g.setColour(juce::Colour(0xffd9dadc));
            g.drawText(t, r, juce::Justification::centred);
        };
        for (auto& l : labels) label(l.text, l.cx, l.cy);
        if (!sync) label("TEMPO", 1190, 188);

        // MID / SIDE
        g.setFont(juce::Font(juce::FontOptions(44.f * sc, juce::Font::bold | juce::Font::italic)));
        const bool side = ms.getToggleState();
        g.setColour(side ? juce::Colour(0xff94959a) : juce::Colours::white);
        g.drawText("MID", juce::Rectangle<float>(S(760), S(55), S(160), S(60)), juce::Justification::centredLeft);
        g.setColour(side ? juce::Colours::white : juce::Colour(0xff94959a));
        g.drawText("SIDE", juce::Rectangle<float>(S(760), S(115), S(160), S(60)), juce::Justification::centredLeft);

        // iconos de altavoz junto a SEP (estrecho / ancho)
        auto speaker = [&](float cx, float cy, float sz, bool apexRight) {
            const float d = apexRight ? 1.f : -1.f;
            juce::Path p;
            p.addRectangle(S(cx - d * sz * 0.5f) - (apexRight ? 0.f : S(sz * 0.14f)), S(cy - sz * 0.5f),
                           S(sz * 0.14f), S(sz));
            p.startNewSubPath(S(cx - d * sz * 0.3f), S(cy - sz * 0.5f));
            p.lineTo(S(cx + d * sz * 0.5f), S(cy));
            p.lineTo(S(cx - d * sz * 0.3f), S(cy + sz * 0.5f));
            p.closeSubPath();
            g.setColour(juce::Colour(0xff8c8d91));
            g.fillPath(p);
        };
        speaker(1920, 610, 34, true);
        speaker(2060, 610, 46, false);

        // logo "FC REEVERB 2"
        drawLogoText(g, "FC",      { S(1340), S(550), S(125), S(90) },  juce::Colour(0xfff4f4f5), juce::Colour(0xff8d8e92));
        drawLogoText(g, "REEVERB", { S(1470), S(565), S(285), S(75) },  juce::Colour(0xffe6e6e8), juce::Colour(0xff7b7c80));
        drawLogoText(g, "2",       { S(1762), S(545), S(92),  S(120) }, juce::Colour(0xffffe54d), juce::Colour(0xffe2b600));
        g.setColour(accent());
        g.fillRect(S(1337), S(652), S(413), S(11));
    }

    void resized() override {
        const double sc = getWidth() / (double) kDesignW;
        auto place = [sc](juce::Component& c, double cx, double cy, double w, double h) {
            c.setBounds(juce::roundToInt((cx - w / 2) * sc), juce::roundToInt((cy - h / 2) * sc),
                        juce::roundToInt(w * sc), juce::roundToInt(h * sc));
        };
        for (auto& c : ctls) place(c->s, c->cx, c->cy, c->w, c->h);
        place(ms, 716, 115, 58, 120);
        place(led, 1190, 125, 56, 56);
        place(division, 1190, 188, 130, 44);
        place(cylinder, 327, 380, 620, 520);
        place(prev, 60, 52, 70, 54);
        place(next, 595, 52, 70, 54);
        place(presetBox, 327, 52, 430, 54);
        place(sizeBtn, 570, 672, 150, 46);
        sizeBtn.setButtonText("UI " + juce::String(currentPercent()) + "%");
    }

private:
    struct Ctl {
        juce::Slider s;
        std::unique_ptr<APVTS::SliderAttachment> att;
        double cx = 0, cy = 0, w = 0, h = 0;
    };
    struct Lbl { juce::String text; float cx, cy; };

    // Texto del logo ajustado al rectangulo, con relleno degradado y sombra
    static void drawLogoText(juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r,
                             juce::Colour top, juce::Colour bottom) {
        juce::GlyphArrangement ga;
        ga.addLineOfText(juce::Font(juce::FontOptions(100.f, juce::Font::bold | juce::Font::italic)), t, 0.f, 0.f);
        juce::Path p;
        ga.createPath(p);
        if (p.isEmpty()) return;
        p.scaleToFit(r.getX(), r.getY(), r.getWidth(), r.getHeight(), false);
        g.setColour(juce::Colour(0x99000000));
        g.fillPath(p, juce::AffineTransform::translation(r.getHeight() * 0.025f, r.getHeight() * 0.04f));
        g.setGradientFill(juce::ColourGradient(top, 0.f, r.getY(), bottom, 0.f, r.getBottom(), false));
        g.fillPath(p);
    }

    int currentPercent() const { return juce::roundToInt((double) getWidth() * 100.0 / (double) kBaseW); }

    void showSizeMenu() {
        static constexpr int pct[] = { 50, 75, 100, 125, 150, 200 };
        juce::PopupMenu m;
        m.addSectionHeader("Tamano de la ventana");
        for (int i = 0; i < 6; ++i)
            m.addItem(i + 1, juce::String(pct[i]) + "%", true, std::abs(pct[i] - currentPercent()) < 3);
        juce::Component::SafePointer<FCReeverbEditor> safe(this);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&sizeBtn), [safe](int r) {
            if (safe == nullptr || r <= 0) return;
            const int w = juce::roundToInt((double) kBaseW * pct[r - 1] / 100.0);
            safe->setSize(w, juce::roundToInt((double) w * kDesignH / kDesignW));
        });
    }

    void knob(APVTS& st, const char* id, const char* name, double cx, double cy, double d, double ly) {
        auto c = std::make_unique<Ctl>();
        c->cx = cx; c->cy = cy; c->w = d; c->h = d;
        c->s.setSliderStyle(juce::Slider::RotaryVerticalDrag);
        c->s.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
        c->s.setRotaryParameters(juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
        c->att = std::make_unique<APVTS::SliderAttachment>(st, id, c->s);
        labels.push_back({ name, (float) cx, (float) ly });
        ctls.push_back(std::move(c));
    }

    void fader(APVTS& st, const char* id, const char* name, double cx, double cy, double w, double h, double ly) {
        auto c = std::make_unique<Ctl>();
        c->cx = cx; c->cy = cy; c->w = w; c->h = h;
        c->s.setSliderStyle(juce::Slider::LinearVertical);
        c->s.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
        c->att = std::make_unique<APVTS::SliderAttachment>(st, id, c->s);
        labels.push_back({ name, (float) cx, (float) ly });
        ctls.push_back(std::move(c));
    }

    void stepPreset(int dir) {
        const int n = presetBox.getNumItems();
        if (n == 0) return;
        const int cur = presetBox.getSelectedId() - 1;
        presetBox.setSelectedId(((cur + dir + n) % n) + 1, juce::sendNotificationSync);
    }

    juce::AudioProcessor& owner;
    FCLook look;
    CylinderView cylinder;
    std::vector<std::unique_ptr<Ctl>> ctls;
    std::vector<Lbl> labels;
    juce::ToggleButton ms, led;
    juce::ComboBox division, presetBox;
    juce::TextButton prev, next, sizeBtn;
    std::unique_ptr<APVTS::ButtonAttachment> msAtt, ledAtt;
    std::unique_ptr<APVTS::ComboBoxAttachment> divAtt;
};

} // namespace fcr
