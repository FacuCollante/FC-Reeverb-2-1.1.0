// FC Reeverb 2: presets de fabrica. Para agregar uno nuevo, copia una linea de la tabla y cambia los valores.
// Orden: nombre, lowcut(Hz), highcut(Hz), predelay(ms), size(%), diff(%), mod(%), rate(Hz),
//        bass(x), cross(Hz), decay(s), damp(Hz, 20000 = off), dry(%), early(%), wet(%), width(%), side
#pragma once
#include <vector>

namespace fcr {

struct Preset {
    const char* name;
    float lowcut, highcut, predelay, size, diff, mod, rate, bass, cross, decay, damp, dry, early, wet, width;
    bool side;
};

inline const std::vector<Preset>& presets() {
    static const std::vector<Preset> p {
        { "Init",              80, 10000, 20,  50, 80, 20, 0.6f, 1.0f, 400,  2.0f,  7000, 100, 30, 30, 100, false },
        { "Ambiente corto",   150, 14000,  0,  15, 60, 10, 0.7f, 0.8f, 300,  0.4f, 12000, 100, 45, 15,  90, false },
        { "Sala pequena",     100, 12000,  8,  25, 70, 15, 0.5f, 0.9f, 350,  0.9f,  9000, 100, 35, 22, 100, false },
        { "Sala grande",       80, 10000, 25,  60, 80, 20, 0.6f, 1.1f, 400,  2.2f,  6500, 100, 25, 28, 110, false },
        { "Voz limpia",       150, 11000, 30,  45, 75, 15, 0.6f, 0.7f, 300,  1.5f,  8000, 100, 15, 18, 100, false },
        { "Plate brillante",  120, 16000,  0,  40, 95, 35, 0.9f, 0.8f, 300,  1.8f, 20000, 100,  0, 30, 100, false },
        { "Hall",              70,  9000, 35,  80, 85, 25, 0.5f, 1.2f, 450,  3.5f,  6000, 100, 20, 30, 120, false },
        { "Catedral",          60,  7500, 50, 100, 90, 30, 0.4f, 1.4f, 500,  8.0f,  4500, 100, 10, 32, 140, false },
        { "Espacio oscuro",   100,  4500, 40,  90, 90, 40, 0.3f, 1.8f, 600, 12.0f,  3000, 100,  5, 40, 160, false },
        { "Efecto lejano",    200,  6000, 80,  70, 85, 30, 0.5f, 1.0f, 400,  4.0f,  5000,  40,  5, 60, 150, false },
    };
    return p;
}

} // namespace fcr
