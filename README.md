# IRK Tap v0.2  (IRK STUDIOS)

Plugin VST3 (efecto) que detecta golpes en tiempo real desde un micrófono
y dispara sonidos con capas por velocity y variaciones.

## Novedades v0.2
- 9 instrumentos incluidos (sintetizados): Kick, 808 Sub, Snare, Clap, Conga, Bongo, Tom, Hi-Hat, Rim.
- Carga tus propios sonidos reales (carpetas de .wav) - ver abajo.
- Perilla CURVE: ajusta qué tan fuerte hay que golpear para llegar a velocity alta.
- Lectura del último golpe (VEL 0-127 y capa SOFT/MID/HARD) en el osciloscopio.
- Botones FOLDER (abre tu carpeta de instrumentos) y RESCAN (recarga).

## Tus propios sonidos
Carpeta: Documentos\IRK STUDIOS\IRK Tap\Instruments\  (se crea sola al abrir el plugin)
1. Crea una subcarpeta por instrumento (ej. "Mi Bombo").
2. Mete archivos .wav / .aif / .flac (golpes cortos, hasta 4 s; se mezclan a mono).
3. Pulsa RESCAN.
Capas de fuerza:
- Si el nombre del archivo contiene soft, mid o hard (kick_soft_01.wav), se usa esa capa.
- Si no, el plugin los ordena por volumen y los reparte en 3 capas.
- Varios archivos en la misma capa = variaciones que rotan (así se siente real).
- Con un solo archivo, tu fuerza de golpe cambia el volumen.

## Actualizar en GitHub
Sube estos archivos al mismo repositorio (Add file > Upload files); los que ya existen se reemplazan.
GitHub recompila solo en la pestaña Actions. Descarga el artifact y reemplaza la carpeta
"IRK Tap.vst3" en C:\Program Files\Common Files\VST3\ (cierra FL Studio antes de copiar).

## Compilar en tu PC (alternativa)
    cmake -B build -G "Visual Studio 17 2022"
    cmake --build build --config Release
Resultado: build\IRKTap_artefacts\Release\VST3\IRK Tap.vst3

## Uso en FL Studio
1. "IRK Tap" en un canal del Mixer, con tu micrófono como entrada.
2. Ajusta THRESHOLD hasta que solo los golpes disparen (línea punteada del osciloscopio).
3. Usa auriculares para evitar que el sonido vuelva al micrófono.

## Prueba del motor (opcional)
    g++ -std=c++17 -O2 tests/core_test.cpp -o core_test && ./core_test
