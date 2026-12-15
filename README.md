# TIT Q

**Free 32-band equaliser (VST3 for Windows and macOS, AU for macOS)** with per-band dynamics, spectral dynamics (SP), curves measured on classic analogue equalisers, sidechain (internal, external, free detection band or another band), lookahead, stereo width, undo/redo, A/B, auto gain and **minimum, linear or mixed phase**. Free, open source (AGPLv3), no registration, no ads.

![TIT Q with EQ curve and live spectrum](docs/tit-q.jpg)

## Features
- Up to 32 bands (created one by one with a click; band picker "Band: N" with arrows and a 4-column list): bell (with a Slope control: 12 dB/oct is the classic bell; from 18 up to 96 dB/oct it becomes a flat-top bell with steep sides), low/high shelf, low/high cut (continuous slopes from 6 up to 120 dB/oct), tilt shelf, notch, band pass, all pass, and character bands: **SL TIT** (bell, high-pass, low-pass, low and high shelf), **AP TIT** (bell, low and high shelf), **BOOBTEC** (low and high), **TIT 250** and **TIT SKY**. Shelves and cuts of the character bands are free in frequency, interpolated between measured points; the emulated shelves (SL TIT and AP TIT, low and high) are limited to the measured range and cannot be dragged beyond it. The character bands follow curves measured on reference equalisers (frequency, Q and gain interaction).
- Band panel: click on the graph to create a band; the panel at the bottom has the curve menu (Bell, Low Shelf, Low Cut, High Shelf, High Cut, Notch, Band Pass, Tilt Shelf, Flat Tilt, All Pass and the character curves). It only shows the knobs that the chosen curve uses; the dynamics knobs appear when Dynamic is on.
- **Dynamic bands**: each band can compress or expand by level, with its own detector, threshold, ratio, knee, attack, release, an internal or external sidechain and an optional free detection band. A transparent coloured shadow shows the dynamic range of each band (colours editable per band or by frequency range).
- **SP spectral dynamics**: reduces or boosts only the frequencies of a band that cross the threshold (Auto or absolute threshold, range, density, spectral tilt, From/To range, compress or expand, own sidechain and own shadow).
- Every band is drawn with its own translucent coloured fill (its curve against the 0 dB line); the selected band is brighter. Drag a box over empty space to select several bands (Shift/Ctrl + click adds or removes one, Ctrl+A selects all) and press Delete to remove them all at once. A plain click on empty space still creates a band.
- **Undo / Redo** (buttons or Ctrl+Z, Ctrl+Y / Ctrl+Shift+Z; history of up to 300 steps while the editor is open), **A/B** with copy to the other slot, and **Auto Gain** (matches the output level to the input level so you compare at equal loudness; off by default, and Settings can make it start on).
- Copy / paste bands between instances (Ctrl+C / Ctrl+V or the "..." menu; goes through the system clipboard). Settings: minimum and maximum frequency shown in the graph (down to 5 Hz and up to 30 kHz, also at 44.1/48 kHz).
- Dynamics extras: **lookahead** (0-20 ms; the detectors see the signal before it is processed, latency is reported), a band can take its detector from **another band's dynamic activity** (SC: Band N), and a global **stereo width** control (0-200 %).
- **Spectrum grab**: Alt + click on the graph creates a bell at the nearest spectrum peak; drag up or down to boost or cut it. **Piano**: an optional keyboard under the graph; click a key to put the active band on that note.
- Display: dB scale from ±3 to ±30 (fixed or growing while you drag, with a smooth animation), FFT or RTA analyser (spectrum scaled like TIT METER); startup scale and analyser are set in Settings. The default language is English, with a selector in Settings.
- **Gain range ±30 dB**: every band's gain and the Range of the Dynamic and SP sections go from -30 to +30 dB (the displayed scale already reached ±30).
- **Smooth display**: the curves and the spectrum are redrawn 60 times per second. Changing the lookahead is crossfaded, so it does not click while you move it.
- **Spectrum colours**: the analyser colour after the EQ, before the EQ and for the external sidechain can be changed in Settings.
- **Level line on the THR knobs**: a thin line around the Threshold knob of Dynamic and SP shows the level that the selected band is receiving, so you can set the threshold against the real signal. Its colour is set in Settings (white by default).
- **Mouse wheel**: over a band it changes the Q; over a Low Cut or High Cut it steps through the slopes (6 to 120 dB/oct). Settings has a single wheel-sensitivity slider that scales every wheel edit (Q, cut slope, ATTIT, sidechain Q), so it can be tuned for any mouse.
- **Auto release** (button A) for Dynamic and SP, with the same two-stage behaviour as TIT MB; **Solo** on cut bands lets you hear what is being removed.
- Stereo, Mid/Side or L/R processing, solo per band, live curve with the resting-dynamics "ghost" curve, spectrum analyser.
- Clean start: no bands. One click on an empty part of the graph creates a band in the first free slot; double-click switches it on or off. A click at the very low end creates a high-pass; at the high end, a low-pass.
- Presets (`.titq`, full state of all bands), a default click-action preset and a Settings button (click zones, colours, dB scale, analyser, frequency range, auto gain).

## Phase
- **Min**: minimum phase, with optional oversampling.
- **Linear**: the bands become one symmetric FIR filter with no phase shift. The plugin reports its latency to the host.
- **Mixed**: minimum phase below ~500 Hz and linear phase above it. Bass without pre-ringing, treble without phase shift; same magnitude and latency as Linear.
- **Quality** Low / Medium / High / Max sets the filter length. At 48 kHz the latency is 1280 / 2304 / 4352 / 8448 samples. More quality means more precision in the bass and more latency.
- Linear-phase filters produce pre-ringing on steep cuts and strong bass boosts; that is inherent to linear phase.

## Character bands
- **TIT 250**: bell with adjustable Q from 0.393 (wide) to 2.121 (narrow).
- **TIT SKY**: 12 dB/oct high shelf whose frequency and Q follow measured curves as the gain increases (up to 10.14 dB).
- **BOOBTEC**: Low = low-shelf type with a four-position frequency selector (20 / 30 / 60 / 100); High = treble band with seven frequencies, bandwidth and attenuation selector. Boost (BOOB) and attenuation (ATTIT) controls; dragging the node up/down moves BOOB.
- **AP TIT**: bell with automatic Q that depends on the gain, plus low and high shelves whose corner follows the selected frequency and the gain.
- **SL TIT**: bell, 18 dB/oct high-pass, 12 dB/oct low-pass and two shelves.

## Engine
Coefficients are interpolated sample by sample (no zipper noise), bells and shelves near Nyquist are designed against the analogue prototype so oversampling is not needed, and the 32 bands are chained in 64-bit.

## Install
Download the latest build from *Actions* → artifact `TITQ-all`, copy `TIT Q.vst3` to your VST3 folder and rescan in your DAW.
Unsigned macOS builds: `xattr -cr "TIT Q.vst3"` (or `.component`).

## Build from source
`cmake -B build && cmake --build build --config Release`. Needs CMake 3.22+ and a C++17 compiler; JUCE 8 is downloaded automatically. Core tests (no JUCE): `g++ -std=c++17 -O1 tests/eq_test.cpp -o eq_test && ./eq_test`.

## License
Free software under the **GNU AGPLv3** (see `LICENSE`), built with JUCE 8. Source: https://github.com/TIT-Audio/TIT-Q
All trademarks belong to their owners; TIT Q is not affiliated with or endorsed by anyone.

---

## Resumen en español
TIT Q es un ecualizador gratuito de 32 bandas (VST3 y AU) con dinámica por banda, dinámica espectral (SP), sidechain, bandas de carácter medidas (SL TIT, TIT 250, AP TIT, TIT SKY, BOOBTEC) y fase **mínima, lineal o mixta**. Idioma por defecto: inglés (cambiable en Ajustes). Se empieza sin bandas: un clic en la gráfica crea una. Licencia AGPLv3.

## Display and dynamics

- **dB scale**: ±3 to ±30 dB (selector top right). The startup scale (12 by default), the startup meter (FFT or RTA) and whether the scale stays fixed or grows by itself when a band is dragged to the edge are chosen in Settings.
- **Dynamic shadow**: when a band is dynamic, a very transparent coloured shadow shows the range between its resting curve and its curve at full dynamics. Each band has its own colour (or colour by frequency range), editable in Settings.
- **SP (spectral dynamics)**: a per-band button next to Dynamic, independent from the normal dynamics (both can run together). Absolute threshold in dB like a spectral dynamic EQ (top value = Auto, relative to the spectral surroundings), range (negative cuts, positive boosts), ratio, knee, attack, release, density (low = wide triggered areas, high = narrow and specific), a Spectral Tilt button (3 dB/oct on the trigger signal, on by default), a From/To range, Compress or Expand mode, and its own sidechain (internal or external, optionally a free frequency band). Its own blue shadow (colour editable in Settings). One shared 2048-point STFT; it adds 2048 samples of latency only while some band uses SP.
- **BOOBTEC**: dragging the node up/down on the graph moves its Boob control.

## SL TIT (Bell / High-pass / Low-pass / Low Shelf / High Shelf)

SL TIT is a submenu. All the curves were measured on the reference console channel strip with pink noise:

- **Bell**: as before (Q between 0.303 and 2.254).
- **High-pass**: 3-pole (18 dB/oct) filter, the frequency is the -3 dB point (16 to 415 Hz).
- **Low-pass**: 2-pole (12 dB/oct) filter, the frequency is the -3 dB point (3 to 20 kHz).
- **Low Shelf** (30 to 450 Hz) and **High Shelf** (1.5 to 16 kHz): shelves with a fixed gentle slope. The frequency you set is the knob frequency of the original, which is not the corner of the shelf: the plugin converts it with the measured tables (for example the 30 Hz position has its corner near 80 Hz).

## AP TIT (Bell / Low Shelf / High Shelf)

AP TIT is a submenu. The two shelves were measured on the reference 4-band proportional-Q unit with pink noise (every frequency position, boost and cut). Their frequency is free: the corner is interpolated between the measured positions (and extrapolated beyond them), and it also moves with the gain like the reference does (high shelf corner rises with boost; low shelf corner drops slightly). Fit error is about 0.1 dB at the measured points. The SL TIT shelves and cuts are also free in frequency now, interpolated between the measured points.

## BOOBTEC (Low / High)
BOOBTEC is a submenu in the curve list with two bands:
- **Low**: the bass band (20/30/60/100 Hz steps, BOOB and ATTIT), measured against the reference unit.
- **High**: the treble band (3, 4, 5, 8, 10, 12 and 16 kHz, Boost, Atten, Bandwidth and an Atten Sel of 5/10/20 kHz). Measured against the reference unit with pink noise: the peak frequencies, the gain/width relationship and the three Atten Sel shelves follow the measurements (within about 0.5 dB, up to 0.5 dB). The knob tapers of Boost and Atten and the interaction when both are used together were measured too (within about 1 dB); the knob positions were set by dragging fixed distances, so the scale of the intermediate positions is approximate.
