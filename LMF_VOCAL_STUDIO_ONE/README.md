# LMF RECORD'S – VOCAL STUDIO ONE

Plugin VST3 profesional de procesamiento vocal en C++17 y **JUCE 9.0.7**, diseñado para **Windows x64** y compatible con **FL Studio**.

Distribuido bajo licencia **AGPL-3.0** con código fuente abierto y sin dependencias comerciales.

## Cadena DSP en Tiempo Real (Latencia 0 muestras)

1. **Noise Gate**: Puerta de ruido con detector estéreo enlazado, histéresis de 2 dB y controles `Threshold`, `Attack`, `Hold`, `Release` y `Range`.
2. **Noise Reduction**: Reducción tradicional multibanda (3 bandas Linkwitz-Riley fase-coherente: Low/Rumble, Mid/Room, High/Hiss) mediante expansores dinámicos locales sin IA ni conexión. Controles `Amount`, `Sensitivity` y `Reduction`.
3. **Equalizer**: Ecualizador de 3 bandas (`Low` Shelf 110 Hz, `Mid` Bell 1.8 kHz, `High` Shelf 8.5 kHz) con suavizado de parámetros y curva de respuesta en tiempo real calculada directamente desde los coeficientes biquad.
4. **Compressor**: Compresor vocal feed-forward de codo suave (3 dB) con detector híbrido RMS/pico y medidor real de reducción de ganancia (`Threshold`, `Ratio`, `Attack`, `Release`, `Makeup Gain`).
5. **De-Esser**: Detector paso-banda en sidechain (`Frequency` 3–10 kHz) y atenuación dinámica proporcional de sibilancias (`Threshold`, `Amount`).
6. **Stereo**: Procesamiento Mid/Side mono-compatible (`Width` 0–200%, filtro paso-alto en Side) y contorno armónico de claridad (`Presence`).
7. **Delay**: Línea de retardo estéreo preasignada con interpolación lineal fraccional, filtrado vocal en el lazo de feedback (`Time`, `Feedback`, `Mix`).
8. **Reverb**: Red estéreo de 8 filtros comb amortiguados y 4 difusores all-pass con pre-delay y mezcla continua de carácter (`Room`, `Hall`, `Plate`, `Mix`).
9. **Output**: Etapa de ganancia suavizada (`Gain`), limitador de picos en tiempo real (`Ceiling -0.3 dBFS`) y medidores de entrada, salida, reducción de ganancia y clipping.

> Nota técnica: El limitador de salida atenúa picos transitorios dentro del plugin, pero no garantiza protección absoluta contra sobrecargas producidas en etapas posteriores de la cadena del DAW. La reducción de ruido tradicional atenúa ruido de fondo estacionario según el umbral configurado y no elimina automáticamente cualquier tipo de ruido complejo.

## Funciones Generales

- Activación/desactivación individual por cada uno de los 9 módulos.
- **Global Bypass** y comparación **A/B** persistente.
- Presets integrados: *Vocal Natural*, *Studio Clean*, *Vocal Presence*, *Podcast* y *Warm Voice*, además de guardar y cargar presets en disco.
- Restauración de valores predeterminados.
- Automatización completa de parámetros en FL Studio y guardado/restauración del estado del proyecto.
- Interfaz luminosa moderna (blanco/gris claro, texto oscuro, dorado LMF RECORD'S, azul eléctrico activo, verde señal, rojo clipping) con renderizado optimizado a ~30 FPS fuera del hilo de audio.

## Compilación en Windows x64

### Requisitos
- CMake >= 3.22
- Visual Studio 2022 (MSVC x64) o Build Tools
- Git (para descargar JUCE 9.0.7 automáticamente si no existe la carpeta `JUCE/`)

### Comandos
```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

El plugin compilado se genera en:
`build/LMFVocalStudioOne_artefacts/Release/VST3/LMF RECORD'S - Vocal Studio One.vst3`

## Compilación automática en GitHub Actions

El repositorio incluye `.github/workflows/build-windows.yml`, que descarga **JUCE 9.0.7**, compila en `windows-latest` (Release x64), ejecuta las pruebas automatizadas y publica el archivo `.vst3` empaquetado como artefacto descargable.
