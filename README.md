# IRK Riser (v0.2) — IRK.STUDIOS

VST3 que graba tu toma vocal desde el DAW, detecta las palabras, y con la palabra elegida genera risers
(reverse reverb, shimmer, stutter build, granular, gated, tape rise) o stutters. Lo arrastras al DAW como WAV.

## Compilar el VST3 con GitHub Actions
1. Crea un repo nuevo en GitHub y sube todo el contenido de esta carpeta (incluida `.github/`).
2. Pestaña **Actions** -> workflow **Build IRK Riser** (corre solo con cada push, o con *Run workflow*).
3. Al terminar, descarga el artifact **IRK-Riser-VST3-Windows** y copia `IRK Riser.vst3` a
   `C:\Program Files\Common Files\VST3\`. En FL Studio: *Options -> Manage plugins -> Find installed plugins*.

## Uso
1. Pon el plugin en un mixer insert (o en el canal de la voz). Sube BPM auto desde el host (HOST), o arrastra la caja BPM.
2. **CAPTURE** -> dale play a la voz en tu DAW -> **STOP**. Tambien puedes arrastrar un audio al plugin.
3. Aparecen las palabras detectadas: clic en una, o arrastra para elegir una region (puedes ajustar los bordes).
4. El riser se genera solo y se escucha (PREVIEW). Cambia tipo (flechas sobre la onda), largo (beats/compases), reverb, pitch, sweep, noise, tremolo, phaser, chorus, low cut.
5. **DRAG TO DAW**: arrastra el boton a la playlist (doble clic = guardar WAV). El largo ya esta sincronizado al BPM: termina justo donde cae el beat si lo alineas.
6. Modo **STUTTERS**: repeticiones, rate (1/4..1/64), fade in, pan, reverse, aceleracion y reverb.
7. Monitor: VOX ONLY (solo el riser), WITH BEAT (riser + tu mezcla), BEFORE / AFTER (palabra seca y luego riser).

## Estructura
- `Source/dsp/IrkEngine.h` motor de audio (C++ puro, sin JUCE). `tests/engine_test.cpp` lo prueba offline.
- `Source/PluginProcessor.*` captura, render en hilo aparte, presets, estado (la toma se guarda con el proyecto).
- `Source/PluginEditor.*` interfaz. `Source/Presets.h` presets de fabrica (flechas < > arriba a la derecha).

## Novedades v0.2
- Clic o arrastre en la barra OUTPUT para escuchar el riser desde cualquier punto.
- Barra de ayuda en vivo (pasa el mouse por cualquier cosa) y boton `?` con la guia completa.
- Nuevas perillas: CURVE (cuando sube el pitch), HP RISE, DRIVE, END FADE, ECHO.
- Espectro y osciloscopio en vivo, cabecera con el logo IRK.STUDIOS que brilla con el audio.
- 49 presets por categorias (flechas < >, rueda del mouse, lista por categorias) y boton de dado (sonido aleatorio).
- Cada preset suena al instante al elegirlo.

## Novedades v0.3
- El preview ahora funciona como en los videos: se ve la toma, el riser crece hacia la palabra y luego suena la toma (botón **TAKE AFTER RISER**, activado por defecto). Una línea marca dónde termina el riser y empieza la toma.
- Al arrastrar a FL Studio se exporta solo el riser (tu vocal ya está en la pista): colócalo justo antes de la palabra.
- Nuevos presets "Wave Rise" al inicio de la lista (1 bar, 2 bars, 2 beats, wide, shimmer).

## Novedades v0.4
- **PUMP / ONDA** ahora es el bloque grande del centro: dibujo de la curva en vivo (arrastra ←→ = forma, ↑↓ = fuerza, clic derecho = elegir forma), 5 formas (Onda, Triángulo, Cuadrada, Pulso, Sidechain), velocidad, fuerza, forma y acelerar. Se activa solo al tocarlo.
- 12 presets nuevos de categoría PUMP (Slow Pump, Square Pump, Sidechain Swell...).
- **CON TU TOMA**: escuchas la toma completa con el riser cayendo justo en tu palabra, con transición limpia (fundido corto). El marcador blanco es el punto de inicio: clic = reproducir desde ahí, **ESPACIO** = play/pausa y vuelve a sonar desde ese punto.
- **LARGO** en compases con botones (¼ ... 8) y los segundos que dura; por defecto 1 compás.
- Botón **ARRASTRAR AL DAW** grande a todo lo ancho.
- Textos de funcionamiento en español.

## Novedades v0.5
- Ventana mucho más chica posible (mínimo ~40 %) y abre ajustada a tu pantalla.
- Tercera barra **SOLO EL RISER**: la onda del riser sola, con el pump moviéndose en vivo.
- **Shift / Ctrl + clic** en palabras: mantiene varias encendidas; cada una recibe su riser en el ejemplo y se ven por separado abajo.
- El pump (velocidad, fuerza, forma, acelerar) ahora se aplica **en vivo** mientras suena; las perillas tienen puntitos de referencia.
- Arreglado: el dibujo de la forma no se actualizaba (ahora se repinta siempre).
- Botones **?** en cada bloque explicando para qué sirve; selector de LARGO con números legibles.
- Las tres barras de onda ahora van alineadas en el tiempo.

## Novedades v0.6
- **Textos corregidos**: las tildes y la ñ se veían raras (como en ruso) por cómo se escribían en el código. Ahora todo está en UTF-8.
- Los **?** abren un panel grande dentro del plugin, con letra grande y colores de la marca (clic en cualquier parte lo cierra).
- **Secuenciador** (15 tipos nuevos, se eligen en el selector de tipo, que ahora tiene secciones): Hype repetido, Sirena, Trocitos al azar, Roll acelerado, Tape Stop, Chops Trap / 4x4 / Sincopados / Rolls / Melodía / Caóticos, y los de beat (Cortes, Stutter, Roll de caja, Reverso + Drop). Perillas propias: Densidad, Trozos, Puerta, Swing, Acelera, Semilla.
- Presets nuevos: categorías **SECUENCIA** (14), **BEAT** (6) y **COMPLEJOS** (12 risers por capas).

## Novedades v0.7
- La ventana recuerda el tamano que le pusiste al cerrar/abrir.
- Nuevo selector "SOLO RISER / RISER + PALABRA / TODA LA TOMA": con RISER + PALABRA el resto de la toma queda en silencio y no se cuela.
- Boton SELECCION AUTO (vuelve a la palabra que elige el plugin) y zoom + / - / TODO sobre la toma (rueda = mover, Ctrl + rueda = zoom, clic derecho + arrastrar = mover).
- Bordes de seleccion gruesos con flecha y zona de agarre mas grande; se puede seleccionar justo al inicio de la toma y trozos muy pequenos.
- Perilla LARGO (conectada a los botones LARGO).
- Las flechas de presets se quedan dentro del modo (Riser / Stutters) y al cambiar de modo carga un preset de ese modo.
- El dado ya no reproduce solo.
- 9 presets nuevos suaves (categoria SUAVES).
- Los "?" abren una burbuja pequena junto al signo en vez de cubrir todo el plugin.


## Novedades v0.8
- Textos de perillas en blanco con brillo, mas grandes; textos auxiliares mas claros.
- ARRASTRAR AL DAW con aura pulsante, brillo que cruza y chispas.
- ACELERAR tambien en RISER normal: tu palabra se repite cada vez mas rapido antes de entrar al riser.
- Rotulos: "PRESETS COMPLETOS" arriba y "TIPO DE RISER" junto al selector de tipo; elegir un tipo reinicia las perillas.
- Selector SOLO RISER / RISER + PALABRA / TODA LA TOMA mas grande.
- El tamano de la ventana se guarda solo cuando lo cambias a mano y se conserva al cerrar/abrir.

## Novedades v0.9
- Cuadros de acceso rapido (RISER NORMAL, PUMP, STUTTER BUILD, GATED, STUTTERS) con < > dentro de cada estilo.
- El artefacto de Windows incluye INSTALAR.bat y LEEME.txt.
- Sugerencias de palabras en la toma mucho mas visibles.
- Segunda categoria REVERSE renombrada a REVERSE 2.
- BPM: ya no se desactiva la sincronizacion con el DAW por un clic accidental; el boton DAW muestra el BPM del DAW si esta apagado.

## Novedades v1.4
- Perilla PANEO (estatico) visible en la pestana principal; SONIDO y PUMP apilados en una sola pestana; cuadros rapidos ordenados de basico a complejo.

## Novedades v1.3
- Favoritos con corazon (guardan el sonido completo, persisten entre proyectos en %APPDATA%/IRK.STUDIOS/riser_favoritos.json) y apartado MIS FAVORITOS.
- CORTES + PITCH: pestana JUEGO (ritmo libre, saltos, rebotes, silencios, trozos, zigzag, semilla).

## Novedades v1.2
- Tipo nuevo CORTES + PITCH (la subida clasica: la voz se repite, cada repeticion mas corta, el pitch sube o baja) con perillas REPETICIONES / RECORRIDO / DESLIZA / ACORTA / ESCALA y cuadros rapidos PITCH SUBE y PITCH BAJA.

## Novedades v1.1
- ENCAJAR AL COMPAS: usa la posicion de la toma en el proyecto (grabada con el DAW en play) para que el riser caiga en un compas exacto; el boton ARRASTRAR AL DAW indica en que compas soltarlo.
- Presets rapidos curados (TOP RISER / PUMP / BUILD / GATED / STUTTERS / TAPE STOP): primero el mejor, vecinos con largo, velocidad y caracter distintos.
- Interfaz compacta con pestanas y perillas/textos mas grandes.

## Novedades v1.0
- ESCUCHAR TROZO (boton, doble clic o ESPACIO sobre la toma): oyes solo la seleccion, sin riser.
- DESHACER / REHACER (Ctrl+Z / Ctrl+Y y botones), 80 pasos: perillas, presets y seleccion.
- PUMP: ACELERAR bipolar (lento -> rapido o rapido -> lento, x2 a x16) + CUANDO (en que parte ocurre). Presets PUMP ACEL.
- FADE IN / FADE OUT en vivo y PANEO automatico (7 recorridos, ancho y velocidad), incluidos al arrastrar al DAW.
- Cuadro rapido y categoria TAPE STOP (9 presets); Gentle Tape Rise movido a TAPE.
- Interruptor del PUMP destacado; ARRASTRAR AL DAW mas grande con espacio alrededor.
