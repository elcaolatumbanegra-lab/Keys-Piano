# KEYS PIANO (VST3, Windows 64 bits)

## Obtener el plugin compilado (sin instalar nada)
1. Crea una cuenta en GitHub y un repositorio nuevo.
2. Sube TODO el contenido de esta carpeta, incluida `.github` (con GitHub Desktop es lo más fácil).
3. Abre la pestaña **Actions**, espera a "Build Windows" y descarga el artefacto `KEYS-PIANO-Windows`.
4. Ejecuta `KEYS_PIANO_Setup.exe`. Instala en `C:\Program Files\Common Files\VST3`.

Compilación local (Visual Studio 2022 + CMake + Git): `cmake -B build -A x64` y `cmake --build build --config Release`.

## Cargarlo
FL Studio: Options > Manage plugins > Find installed plugins. Cubase: VST Plug-in Manager > Rescan.

## Uso
- Pestaña FX: cada clic recorre FX, Mod (phaser/flanger), Dyn (compresor/distorsión), EQ, Env (ADSR), Filter.
- Perillas: arrastrar vertical. Teclas: cuanto más abajo haces clic, más velocidad.
- Favoritos: botón Favorite o clic derecho en un preset. Polyphony: clic para 32/64/128.

## Estado de las pruebas
Probado (`Tests/test.cpp`): 234 presets suenan sin saturar y son distintos entre sí; efectos y filtro cambian el audio.
Pendiente: compilación en Windows, interfaz, guardado/carga y apertura en FL Studio, Cubase, Studio One y Reaper.

## Límites
Sonido sintetizado (sin muestras). 78 instrumentos base x 3 variantes. Solo hay foto de piano; las demás categorías muestran su nombre.
JUCE tiene licencia propia: revísala antes de vender.
