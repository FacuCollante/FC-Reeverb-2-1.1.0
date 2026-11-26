# FC Reeverb 2
Reverb algorítmica propia (VST3 / standalone), con interfaz gris y amarilla, cilindro animado y ventana redimensionable.

## Compilar en Windows
1. Instalar Visual Studio 2022 (Community, con "Desarrollo para escritorio con C++"), CMake y Git.
2. En esta carpeta:

       cmake -B build -A x64
       cmake --build build --config Release

3. Copiar `build/FCReeverb2_artefacts/Release/VST3/FC Reeverb 2.vst3` a `C:\Program Files\Common Files\VST3\`.
4. En FL Studio: Options > Manage plugins > Find installed plugins.

Alternativa sin instalar nada: subir la carpeta a un repositorio de GitHub; el flujo
`.github/workflows/build.yml` compila el VST3 (se descarga desde la pestaña Actions).

## Cambiar el tamaño de la ventana
- Arrastrando la esquina inferior derecha.
- Con el botón "UI 100%" (abajo a la derecha del panel del cilindro): 50 %, 75 %, 100 %, 125 %, 150 % o 200 %.

## Probar solo el motor
    g++ -std=c++17 -O2 test/test.cpp -o test_reverb && ./test_reverb

## Licencia
JUCE tiene su propia licencia (AGPLv3 o comercial). Revisarla antes de distribuir el plugin.
