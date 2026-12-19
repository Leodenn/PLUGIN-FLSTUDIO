# LMF RECORD'S – VOCAL STUDIO ONE

Plugin **VST3** y aplicación **Standalone** de procesamiento vocal profesional desarrollado en **C++17** y **JUCE 9.0.7**, diseñado para **Windows 11 x64** y compatible con **FL Studio**.

Distribuido bajo licencia **AGPL-3.0** con código fuente abierto y cero dependencias comerciales o de pago.

La interfaz abre en **900 × 600 px**, se puede redimensionar y organiza los módulos en pestañas compactas para ajustarse a pantallas de escritorio habituales.

## Cadena DSP en Tiempo Real (Latencia 0 muestras)

1. **Input Stage**: Ganancia de entrada suavizada (`-24` a `+12 dB`), medidor estéreo `L/R` e indicador de clipping independiente con reinicio por clic.
2. **Noise Gate**: Puerta de ruido estéreo con histéresis de 2 dB, filtro key en sidechain (`Off`, `80 Hz HPF`, `120 Hz HPF`, `Vocal Band`), medidor de actividad y controles `Threshold`, `Attack`, `Hold`, `Release` y `Range`.
3. **Noise Reduction**: Reducción tradicional de ruido multibanda offline (3 bandas Linkwitz-Riley LR4 fase-coherente) mediante expansores dinámicos con preservación de voz (`Intensity`, `Threshold`, `Attack`, `Release`, `Mode`: `Gentle` / `Standard` / `Aggressive`).
4. **Equalizer (6 Bandas)**: Ecualizador vocal de 6 bandas reales con curva de respuesta en vivo (`High Pass`, `Low Shelf`, `Low Mid`, `Mid`, `High Mid`, `High Shelf`), activación independiente por banda y controles `Freq`, `Gain` y `Q`.
5. **Compressor**: Compresor vocal feed-forward de codo variable (`Knee` Soft/Hard) con detector híbrido RMS/pico, medidor de reducción de ganancia (`GR`) y controles `Threshold`, `Ratio`, `Attack`, `Release`, `Knee` y `Makeup`.
6. **De-Esser**: Detector paso-banda en sidechain (`Freq` 1–16 kHz) y atenuación dinámica de sibilancias (`Threshold`, `Attack`, `Release`, `Intensity`).
7. **Presence / Stereo**: Contorno de claridad vocal (`Presence`), expansión Mid/Side mono-compatible (`Width` 0–200% con paso-alto de 160 Hz en Side) y `Pan`.
8. **Delay**: Línea de retardo preasignada sin asignaciones en tiempo real (`Mono`, `Stereo`, `Ping Pong`) con filtros `Low Cut` / `High Cut` en el lazo de feedback (`Mix`, `Time`, `Feedback`).
9. **Reverb**: Red estéreo de 8 filtros comb amortiguados y 4 difusores all-pass (`Room`, `Hall`, `Plate`) con controles `Room Size`, `Decay`, `Damping`, `Wet/Dry` y `Pre-Delay`.
10. **Output & Protection Limiter**: Modo analógico opcional (`Analog Mode`), ganancia de salida (`Output Gain`), limitador de picos en tiempo real (`Threshold`, `Ceiling`), medidor de salida e indicador de clipping.

> Nota técnica: El limitador de salida atenúa picos transitorios dentro del plugin, pero no garantiza protección absoluta contra sobrecargas producidas en etapas posteriores del mezclador del DAW. La reducción de ruido tradicional atenúa ruido de fondo estacionario sin requerir IA ni conexión a internet.

## Presets Incluidos (8 Presets de Fábrica)

- `Clean Vocal`
- `Warm Vocal`
- `Deep Voice`
- `Bright Vocal`
- `Podcast`
- `Rap Vocal`
- `Pop Vocal`
- `Studio Recording`

Además incluye comparación **A / B** con función **Copy**, **Global Bypass**, restauración a valores por defecto (`Default` / `RESET`), y guardado/carga de presets `.lmfvocal` en disco.

## Compilación en Windows 11 x64

### Comandos CMake
```powershell
cmake -S LMF_VOCAL_STUDIO_ONE -B LMF_VOCAL_STUDIO_ONE/build -G "Visual Studio 17 2022" -A x64 -DLMF_BUILD_TESTS=ON
cmake --build LMF_VOCAL_STUDIO_ONE/build --config Release --parallel 2
ctest --test-dir LMF_VOCAL_STUDIO_ONE/build -C Release --output-on-failure
```

El plugin VST3 y el ejecutable Standalone se generan dentro de:
- `LMF_VOCAL_STUDIO_ONE/build/LMFVocalStudioOne_artefacts/Release/VST3/LMF RECORD'S - Vocal Studio One.vst3`
- `LMF_VOCAL_STUDIO_ONE/build/LMFVocalStudioOne_artefacts/Release/Standalone/LMF RECORD'S - Vocal Studio One.exe`

## Compilación Automática en GitHub Actions

El repositorio incluye el workflow en la ruta raíz obligatoria `/.github/workflows/build-windows.yml`, que descarga **JUCE 9.0.7**, compila el proyecto en `windows-latest` (`Release x64`), ejecuta `ctest` y `LMFDSPTests.exe`, verifica la generación del paquete `.vst3` + Standalone, y publica el artefacto descargable `LMF_RECORDS_Vocal_Studio_One_Win64.zip`.

## Instalación en FL Studio (Windows 11 x64)

1. Descarga el artefacto `LMF_RECORDS_Vocal_Studio_One_Win64.zip` desde GitHub Actions y descomprímelo.
2. Copia la carpeta completa `LMF RECORD'S - Vocal Studio One.vst3` (de la carpeta `VST3\`) dentro de:
   `C:\Program Files\Common Files\VST3\`
3. Abre **FL Studio** → `Options` → `Manage plugins` → activa **Verify plugins** → pulsa **Find installed plugins**.
4. Busca **LMF RECORD'S - Vocal Studio One** en la lista de efectos y cárgalo en un canal vocal del Mixer.
