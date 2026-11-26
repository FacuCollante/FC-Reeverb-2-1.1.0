#include "../src/ReverbEngine.h"
#include <cstdio>
#include <cstdlib>
using namespace fcr;
int main() {
    int fails = 0;
    for (float fs : { 44100.f, 48000.f, 96000.f })
        for (float t : { 0.5f, 2.f, 6.f }) {
            ReverbEngine e; Params p;
            p.decaySec = t; p.dampHz = 20000; p.dry = 0; p.early = 0; p.wet = 1;
            p.lowCutHz = 20; p.highCutHz = 20000; p.preDelayMs = 0;
            e.setParams(p); e.prepare(fs);
            std::vector<double> en((size_t) (fs * t * 1.5f));
            for (size_t i = 0; i < en.size(); ++i) { float l, r, x = i == 0; e.process(x, x, l, r); en[i] = l*l + r*r; }
            for (size_t i = en.size() - 1; i-- > 0;) en[i] += en[i + 1];   // integral de Schroeder
            auto at = [&](double db) { size_t i = 0; while (i < en.size() && 10*std::log10(en[i]/en[0]) > db) ++i; return i / fs; };
            const double rt = 2.0 * (at(-35) - at(-5));
            std::printf("fs=%6.0f  pedido=%.1fs  medido(T30)=%.2fs\n", fs, t, rt);
            if (std::abs(rt - t) / t > 0.25) ++fails;
        }
    // estres: parametros extremos y aleatorios con ruido
    ReverbEngine e; e.prepare(48000); float peak = 0; std::srand(1);
    auto u = [] { return std::rand() / (float) RAND_MAX; };
    for (int b = 0; b < 4000; ++b) {
        Params p; p.size = u(); p.diffusion = u(); p.modDepth = u(); p.modRateHz = .05f + 5*u();
        p.bassMult = .25f + 2.25f*u(); p.decaySec = .1f + 19.9f*u(); p.dampHz = 500 + 19500*u();
        p.preDelayMs = 1000*u(); p.crossoverHz = 50 + 1950*u(); p.useSide = u() > .5f;
        e.setParams(p);
        for (int i = 0; i < 512; ++i) { float l, r; e.process(u()-.5f, u()-.5f, l, r);
            if (!std::isfinite(l) || !std::isfinite(r)) { std::puts("NaN"); return 1; }
            peak = std::max({ peak, std::abs(l), std::abs(r) }); }
    }
    std::printf("estres: pico=%.2f, fallos de T60=%d\n", peak, fails);
    return fails || peak > 50;
}
