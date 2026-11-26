// FC Reeverb 2: motor de reverb algoritmica (FDN de 8 lineas). C++17 puro, sin dependencias.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace fcr {

constexpr float kPi = 3.14159265358979f;

struct Params {
    float lowCutHz = 80.f, highCutHz = 10000.f;
    float preDelayMs = 20.f;     // 0..1000
    float size = 0.5f;           // 0..1
    float diffusion = 0.8f;      // 0..1
    float modDepth = 0.2f;       // 0..1
    float modRateHz = 0.6f;      // 0.05..5
    float bassMult = 1.0f;       // 0.25..2.5
    float crossoverHz = 400.f;
    float decaySec = 2.0f;       // 0.1..20
    float dampHz = 7000.f;       // >= 20000 = sin amortiguacion
    float dry = 1.f, early = 0.3f, wet = 0.3f;  // ganancias lineales
    float width = 1.f;           // 0..2
    bool  useSide = false;
};

class Delay {
public:
    void prepare(int maxSamples) { buf.assign((size_t) maxSamples + 4, 0.f); pos = 0; }
    void push(float x) { buf[(size_t) pos] = x; if (++pos == (int) buf.size()) pos = 0; }
    // d = 1 devuelve la ultima muestra escrita
    float read(float d) const {
        const int n = (int) buf.size();
        d = std::clamp(d, 1.f, (float) (n - 2));
        const int i = (int) d;
        const float f = d - (float) i;
        int a = pos - i;  if (a < 0) a += n;
        int b = a - 1;    if (b < 0) b += n;
        return buf[(size_t) a] + f * (buf[(size_t) b] - buf[(size_t) a]);
    }
private:
    std::vector<float> buf;
    int pos = 0;
};

struct OnePole {
    float a = 1.f, z = 0.f;
    void set(float hz, float fs) { a = 1.f - std::exp(-2.f * kPi * std::min(hz, 0.49f * fs) / fs); }
    float lp(float x) { z += a * (x - z); return z; }
    float hp(float x) { return x - lp(x); }
};

class ReverbEngine {
    static constexpr int N = 8, D = 4, E = 6;
public:
    void prepare(double sampleRate) {
        fs = (float) sampleRate;
        pre.prepare((int) (1.01f * fs));
        erLine.prepare((int) (0.2f * fs));
        for (auto& l : lines) l.prepare((int) (0.2f * fs));
        for (auto& a : diff)  a.prepare((int) (0.03f * fs));
        for (auto& f : bass)  f = {};
        for (auto& f : damp)  f = {};
        lowCut = {}; highCut = {};
        phase = 0.f;
        first = true;
        setParams(p);
    }

    void setParams(const Params& np) {
        p = np;
        lowCut.set(p.lowCutHz, fs);
        highCut.set(p.highCutHz, fs);
        for (auto& f : bass) f.set(p.crossoverHz, fs);
        for (auto& f : damp) f.set(p.dampHz, fs);
        if (first) { cur = target(); first = false; }
    }

    void process(float inL, float inR, float& outL, float& outR) {
        // suavizado para evitar clics al mover controles
        const Smooth t = target();
        const float k = 1.f - std::exp(-1.f / (0.05f * fs));
        auto glide = [k](float& c, float v) { c += k * (v - c); };
        glide(cur.pre, t.pre);   glide(cur.scale, t.scale); glide(cur.dry, t.dry);
        glide(cur.early, t.early); glide(cur.wet, t.wet);   glide(cur.width, t.width);

        float x = 0.5f * (p.useSide ? inL - inR : inL + inR);
        x = highCut.lp(lowCut.hp(x));
        pre.push(x);
        x = pre.read(cur.pre);

        // primeras reflexiones
        erLine.push(x);
        static constexpr std::array<float, E> tapL { 7.1f, 13.9f, 22.3f, 31.7f, 43.1f, 58.9f };
        static constexpr std::array<float, E> tapR { 8.3f, 16.1f, 25.7f, 35.3f, 47.9f, 63.7f };
        static constexpr std::array<float, E> tapG { .80f, -.62f, .50f, .41f, -.32f, .25f };
        float erL = 0.f, erR = 0.f;
        for (int i = 0; i < E; ++i) {
            const float s = 0.001f * fs * (0.3f + cur.scale);
            erL += tapG[i] * erLine.read(1.f + tapL[i] * s);
            erR += tapG[i] * erLine.read(1.f + tapR[i] * s);
        }

        // difusion: cadena de all-pass
        static constexpr std::array<float, D> apMs { 4.77f, 3.59f, 12.73f, 9.31f };
        const float g = 0.72f * p.diffusion;
        for (int i = 0; i < D; ++i) {
            const float z = diff[i].read(apMs[i] * 0.001f * fs);
            const float v = x + g * z;
            diff[i].push(v);
            x = z - g * v;
        }

        // red de retardos realimentada
        static constexpr std::array<float, N> baseMs { 29.7f, 34.9f, 41.3f, 46.1f, 53.9f, 61.7f, 70.3f, 79.1f };
        phase += p.modRateHz / fs;
        if (phase >= 1.f) phase -= 1.f;

        std::array<float, N> v;
        float lateL = 0.f, lateR = 0.f;
        for (int i = 0; i < N; ++i) {
            const float len = baseMs[i] * cur.scale * 0.001f * fs;
            const float mod = p.modDepth * 0.0008f * fs
                            * std::sin(2.f * kPi * (phase + (float) i / N));
            const float y = lines[i].read(len + mod);
            lateL += (i & 1) ? -y : y;
            lateR += (i & 2) ? -y : y;

            // ganancia para caer 60 dB en decaySec (graves escalados aparte)
            const float gHi = std::pow(10.f, -3.f * len / (fs * p.decaySec));
            const float gLo = std::pow(10.f, -3.f * len / (fs * p.decaySec * p.bassMult));
            float f = gHi * y + (gLo - gHi) * bass[i].lp(y);
            if (p.dampHz < 20000.f) f = damp[i].lp(f);
            v[i] = f;
        }

        // matriz de Hadamard (ortogonal)
        for (int h = 1; h < N; h <<= 1)
            for (int i = 0; i < N; i += h << 1)
                for (int j = i; j < i + h; ++j) {
                    const float a = v[j], b = v[j + h];
                    v[j] = a + b; v[j + h] = a - b;
                }
        const float norm = 1.f / std::sqrt((float) N);
        for (int i = 0; i < N; ++i) lines[i].push(v[i] * norm + x * ((i & 4) ? -0.5f : 0.5f));

        const float wl = cur.wet * 0.5f * lateL + cur.early * 0.5f * erL;
        const float wr = cur.wet * 0.5f * lateR + cur.early * 0.5f * erR;
        const float mid = 0.5f * (wl + wr), side = 0.5f * (wl - wr) * cur.width;
        outL = cur.dry * inL + mid + side;
        outR = cur.dry * inR + mid - side;
    }

private:
    struct Smooth { float pre, scale, dry, early, wet, width; };
    Smooth target() const {
        return { 1.f + std::clamp(p.preDelayMs, 0.f, 1000.f) * 0.001f * fs,
                 0.25f + 1.75f * p.size, p.dry, p.early, p.wet, p.width };
    }
    Params p;
    Smooth cur {};
    bool first = true;
    float fs = 44100.f, phase = 0.f;
    Delay pre, erLine;
    std::array<Delay, N> lines;
    std::array<Delay, D> diff;
    std::array<OnePole, N> bass, damp;
    OnePole lowCut, highCut;
};

} // namespace fcr
