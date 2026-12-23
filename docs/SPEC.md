# Microwave — Technische Spec

Distortion-Plugin mit sechs Modi im Gehäuse einer 80er-Mikrowelle.
Stand dieses Dokuments: **abgeschlossen, Version 1.0.1.** Alle Phasen erledigt,
Phase 5b (A/B-Vergleich) bewusst nicht durchgeführt.

---

## 1. Stand: was existiert, was fehlt

Stand nach Phase 2 (08.09.2026).

### Fertig (nicht neu bauen)
- CMake/JUCE-8-Projekt, Submodule `libs/JUCE` (8.0.15), `libs/clap-juce-extensions`
- Formate VST3 / AU / CLAP / Standalone, Universal Binary, `COPY_PLUGIN_AFTER_BUILD`
- **Modus-Architektur**: `ModeProcessor`-Interface, `DistortionEngine` als Host mit
  Pre-Gain, allen fünf Modi, 20-ms-Crossfade und Latenz-Angleich auf 65 Samples
- **Alle fünf Modi**: Clipper, Turbo, Tube Amp, Deep Heat, Blackout
- `dsp/FlEmulation.h`, `dsp/Biquad.{h,cpp}`, `dsp/ToneStack.h`
- 22 Parameter nach §3, `MicrowaveAudioProcessor` mit APVTS, State, Latenzmeldung
- **GUI-Gehäuse (2D)**: 860×480, vollständig in Code gezeichnet — Almond-Korpus,
  Holzdekor-Blende, Chromleiste, Hochglanz-Tür mit Fenster, freistehender Chromgriff,
  dunkles Bedienfeld. VFD mit Scanlines und Glasreflex, Membrantasten ‹ ›,
  Kippschalter, großer Pre-Gain-Dial mit Skala 0–10, drei kleine Regler
- Zoom in drei festen Stufen 100/125/150 %, gespeichert als `uiScale` im APVTS-State
- Schriften als BinaryData: Archivo ExtraBold, Barlow Condensed SemiBold,
  Share Tech Mono — alle SIL OFL, Lizenztexte in `assets/fonts/`
- `MicrowaveTests` mit 78 messenden Prüfungen, `MicrowaveCompare` nach §6
- Klang von Modus 1 seit Phase 1 unverändert, belegt durch Nullsummen-Test gegen
  einen eingefrorenen Referenz-Buffer (Abweichung exakt 0 in acht Fällen)

### Offen
- **FL-Referenzen** für den A/B-Vergleich (§6, Schritt 2) — bis dahin sind die Modi 2, 4
  und 5 unverifizierte Rekonstruktionen
- **Presets**, Parameter-Feinschliff — Phase 5
- Politur am Garraum: die Zungen könnten je Modus noch feiner sitzen, das Gitter
  steht recht hoch im Bild

### Offen zur Entscheidung
- **Modus 2, Pegelsprung A/B.** Typ A hebt im Kleinsignal um `k/tanh(k)` an, Typ B nicht.
  Bewusst nicht wegnormiert — erst der Vergleich zeigt, ob das Original das auch tut.
- ~~Modus 3, Richtung des Tone-Reglers~~ — entschieden am 08.09.2026: **positives Tone
  = heller** (High-Shelf +g/2, Low-Shelf −g/2). §4 ist entsprechend korrigiert.

### Entschieden
**Hersteller: Faderhaus.** `COMPANY_NAME "Faderhaus"`.
Entscheidung am 12.11.2026: alle eigenen Plugins erscheinen in der DAW unter
dem Hersteller „Faderhaus" (dem Hub, über den sie installiert werden), damit man sie dort
gesammelt findet. Das ist nur der angezeigte Name.

**Name in der DAW: „FH Microwave".** Alle eigenen Plugins tragen das Präfix „FH" (Faderhaus), damit man sie
in FL Studio von den eingebauten unterscheidet. Seit Version 1.2.0 (06.12.2026) heißen auch Produkt, Bundle und
Standalone so (`PRODUCT_NAME "FH Microwave"`, `FH Microwave.vst3`, `FH Microwave.exe`), wie bei allen
Faderhaus-Plugins; die Release-Assets sind `FHMicrowave.vst3.zip` und `FHMicrowave-Standalone.zip`.

`PLUGIN_MANUFACTURER_CODE Mipe` und `PLUGIN_CODE Micr` bleiben wie sie sind (entschieden am
08.09.2026) — daraus entsteht die VST3-ID, damit bestehende Projekte das Plug-in weiter finden.
`BUNDLE_ID` ist `com.faderhaus.microwave` (Test: `.test`). Unter Windows wirkt sie
nur auf die CLAP-ID; die CLAP wird nicht ausgeliefert.

---

## 2. Architektur-Umbau

Ziel: ein Interface, fünf Implementierungen, ein Umschalter.

```
source/
  PluginProcessor.{h,cpp}     // APVTS, Modus-Wahl, Routing
  ModeProcessor.h             // abstraktes Interface
  modes/ClipperMode.{h,cpp}   // aus DistortionEngine extrahiert
  modes/FastDistMode.{h,cpp}
  modes/TubeAmpMode.{h,cpp}
  modes/ThermalClipMode.{h,cpp}
  modes/BlackoutMode.{h,cpp}
  dsp/FlEmulation.{h,cpp}     // Tension, FL-EQ-Mappings, Fruity-Soft-Clipper
  dsp/ToneStack.{h,cpp}       // Tilt-EQ, Shelf-Filter
```

### Interface
```cpp
class ModeProcessor {
public:
    virtual ~ModeProcessor() = default;
    virtual void prepare (double sampleRate, int maxBlock, int numChannels) = 0;
    virtual void reset() = 0;
    virtual int  getLatencySamples() const = 0;
    // Werte kommen als Klartext (dB, Hz, Prozent 0..1), nicht als normalisierte Params
    virtual void setParameters (const ModeParams&, bool snap) = 0;
    virtual void process (juce::AudioBuffer<float>&) = 0;
};
```

### Regeln für den Umschalter
- **Alle fünf Modi werden in `prepareToPlay` vorbereitet**, nicht erst beim Umschalten —
  sonst allokiert der Moduswechsel im Audio-Thread.
- Beim Wechsel: `reset()` auf dem neuen Modus, `snap = true` beim ersten Block.
- Modi haben **unterschiedliche Latenz** (4x vs. 8x Oversampling). Melde
  `setLatencySamples(maxLatenzAllerModi)` und verzögere den Ausgang jedes Modus auf
  dieses Maximum, damit der Wechsel die Latenz nicht ändert. Ein Latenzsprung im
  laufenden Betrieb bringt jede DAW-Kompensation aus dem Tritt.
- **Crossfade** über 20 ms zwischen altem und neuem Modus, sonst knackt es. Beide Modi
  in dieser Zeit laufen lassen und überblenden.
- Pre-Gain gilt **modusübergreifend** (ein Parameter, ein Regler) — bewusst so gewollt.

### Abweichungen von der obigen Dateiliste (Phase 2, Schritt A)
- `DistortionEngine` bleibt erhalten und wird zum **Modus-Host**: Pre-Gain, die fünf
  Modi, Crossfade und Latenz-Angleich. `PluginProcessor` macht nur noch APVTS →
  `ModeParams`. Grund: die komplette Signalkette muss ohne `AudioProcessor` messbar
  bleiben, sonst ist der Verifikationsplan aus §6 im Konsolen-Test nicht erreichbar.
- `source/ParameterIDs.h` kam dazu — die IDs aus §3 an einer Stelle, damit ein
  Tippfehler beim Kompilieren auffällt und nicht erst als stumme Attachment-Assertion.
- `modes/PassThroughMode.h` ist ein Platzhalter für die Modi 2–5, bis Schritt C sie
  ersetzt. Er verschwindet, sobald alle fünf Modi echt sind.

### Vorlauf beim Moduswechsel
`reset()` auf dem neuen Modus leert dessen Oversampling-Filter und Verzögerungen. Der
Modus liefert danach für die Dauer seiner eigenen Latenz noch Stille. Würde der
Crossfade sofort starten, entstünde dort eine kleine Delle. Deshalb läuft der neue
Modus zuerst `maxLatenz` Samples lang mit Gewicht 0 mit — seine Pipeline ist gefüllt,
bevor er hörbar wird. Ein Wechsel dauert damit `maxLatenz + 20 ms`, bei 48 kHz also
gut 21 ms.

---

## 3. Parameter (vollständig)

Ein Parameter pro Modus und Position, nicht generisch geteilt. Automation bleibt so
lesbar, Presets laden richtig, und der Moduswechsel verbiegt keine Werte.

| ID | Name | Bereich | Default | Modus |
|---|---|---|---|---|
| `mode` | Mode | Choice: Clipper, Turbo, Tube Amp, Deep Heat, Blackout, Wavefold | Clipper | – |
| `preGain` | Pre Gain | 0 … +30 dB (Skew Mitte 12) | +12 dB | alle |
| `clipThreshold` | Threshold | −36 … 0 dB | −6 dB | 1 |
| `clipMix` | Mix | 0 … 100 % | 100 % | 1 |
| `clipOutput` | Output | −24 … +12 dB | 0 dB | 1 |
| `clipCurve` | Curve | Choice: Soft, Hard | Soft | 1 |
| `fdThres` | Thres | 0 … 100 % | 50 % | 2 |
| `fdMix` | Mix | 0 … 100 % | 100 % | 2 |
| `fdPost` | Post | 0 … 100 % | 100 % | 2 |
| `fdType` | Type | Choice: A, B | A | 2 |
| `taHeat` | Heat | 0 … 100 % | 50 % | 3 |
| `taBias` | Bias | 0 … 100 % | 50 % | 3 |
| `taTone` | Tone | −6 … +6 dB | 0 dB | 3 |
| `taClass` | Class | Choice: A, AB | A | 3 |
| `tcDetail` | Detail | 0 … 100 % | 21 % | 4 |
| `tcLowCut` | Low Cut | 20 … 20000 Hz (log) | 317 Hz | 4 |
| `tcSub` | Sub | 0 … 100 % | 50 % | 4 |
| `tcCurve` | Curve | Choice: Hard, Soft | Hard | 4 |
| `boDetail` | Detail | 0 … 100 % | 34.7 % | 5 |
| `boLowCut` | Low Cut | 20 … 20000 Hz (log) | 317 Hz | 5 |
| `boCrush` | Crush | 0 … 100 % | 100 % | 5 |
| `boCurve` | Curve | Choice: Hard, Soft | Hard | 5 |
| `bypass` | Bypass | Bool | aus | alle (seit 17.11.2026, siehe §7 „Bypass-Taste") |
| `wfFold` | Fold | 0 … 100 % | 45 % | 6 |
| `wfSquash` | Squash | 0 … 100 % | 60 % | 6 |
| `wfKick` | Kick | 0 … 100 % | 80 % | 6 |
| `wfShape` | Shape | Choice: Sine, Tri | Sine | 6 |

**Sechster Eintrag in `mode` (23.12.2026).** Gespeicherte Projekte laden unverändert, der State
enthält den Index. **Automation auf `mode`** speichert der Host dagegen als Anteil 0..1, und die
Stufen liegen jetzt bei n/5 statt n/4: wer den Moduswechsel automatisiert hat, muss die Kurve
nachziehen. Die `wf*`-Parameter stehen hinter `bypass`, damit alle bisherigen Plätze bleiben.

Die bestehenden IDs `threshold`, `mix`, `output`, `curve` auf `clip*` umbenennen. Da noch
niemand Projekte damit gespeichert hat, ist das jetzt gefahrlos.

~~Kein Bypass-Parameter — das macht die DAW.~~ Seit dem Redesign vom 17.11.2026 gibt es
einen eigenen, weil die Bypass-Taste im Editor ihn per Attachment braucht (§7).

---

## 4. DSP je Modus

Gemeinsam: Pre-Gain vorne, `ScopedNoDenormals`, keine Allokation in `process`.

### Modus 1 · Clipper — fertig
`T = 10^(threshold/20)`; Soft `y = T·tanh(x/T)`, Hard `y = clamp(x, ±T)`.
4x Oversampling, Dry-Abgriff hinter dem Pre-Gain, latenzkompensiert. Unverändert lassen,
nur in das Modus-System einhängen.

### Modus 2 · Turbo
Nachbau von **Fruity Fast Dist** (PRE, THRES, A/B, MIX, POST). Laut Image-Line-Handbuch
regelt THRES „both the level at which the signal is distorted and the strength of the
waveshaping distortion" — also Einsatzpunkt *und* Stärke in einem Regler.

```
s = fdThres            // 0..1
T = 1 - 0.95*s         // Clip-Niveau fällt 1.0 -> 0.05
k = 0.5 + 3.5*s        // Stärke

Type A (frueher Einsatz, kraeftig):
    y = T * tanh(k * x / T) / tanh(k)

Type B (spaeter Einsatz, schaerferes Knie):
    u = x / T
    y = T * u / pow(1 + pow(|u|, 2k), 1/(2k))

danach: Dry/Wet mit fdMix, dann * fdPost   // Handbuch: Rechtsanschlag = 100 % Pegel
```
4x Oversampling. Dry-Abgriff hinter dem Pre-Gain, um die Oversampling-Latenz
verzögert — wie in Modus 1, sonst kämmt der Mix-Regler.

**Die A/B-Kurven sind eine Annäherung** — das Handbuch sagt nur „nach Gehör wählen".
Sie stehen als zwei getrennte Inline-Funktionen da, damit der A/B-Vergleich (§6) sie
einzeln korrigieren kann.

#### Gemessen am 08.09.2026 (Sinus 1 kHz @ −6 dBFS, Thres 50 %)
Zwei Eigenschaften der obigen Formeln widersprechen den ursprünglichen Beschreibungen;
die Formeln bleiben stehen, die Beschreibungen sind korrigiert:

| | Typ A | Typ B |
|---|---|---|
| Symmetrie | `f(−x) + f(x) = 0` exakt | `f(−x) + f(x) = 0` exakt |
| 2. Harmonische | 8.6·10⁻¹⁶ (Rechenrauschen) | 7.5·10⁻¹⁶ |
| THD | 18.65 % | 4.23 % |
| Kleinsignal-Steigung | `k/tanh(k)` = 2.30 (**+7.2 dB**) | 1.00 (Unity) |
| Sättigung x→∞ | `T/tanh(k)` = 0.537 | `T` = 0.525 |

1. **Beide Kurven sind exakt ungerade** und können deshalb prinzipiell *keine* geraden
   Harmonischen erzeugen. „Type A betont gerade Harmonische" ist mit dieser Formel
   nicht erreichbar — dafür bräuchte es einen asymmetrischen Term, wie ihn Modus 3 hat.
2. **Typ A hebt im Kleinsignal um `k/tanh(k)` an**, Typ B läuft mit Unity. Bei Thres 50 %
   sind das +7.2 dB, bei Thres 100 % (k = 4) rund +12 dB. Ein A/B-Umschalten bei
   gleichem THRES springt also hörbar im Pegel, und Typ A verzerrt bei gleichem
   Eingangspegel deutlich früher. Ob das Original sich so verhält, klärt erst der
   Vergleich aus §6 — bis dahin bewusst **nicht** wegnormiert.

### Modus 3 · Tube Amp — thermisches Clipping
Vorbild: 12AX7-Vorstufe. Die positive Halbwelle wird durch Gitterstrom weich komprimiert,
die negative läuft bis zum harten Cut-off → viel 2., dann 3. Harmonische. Der Kern ist,
dass der Arbeitspunkt **nicht fest** ist: unter Last driftet der Bias und die Versorgung
sackt ein.

```
8x Oversampling.

Hüllkurve (auf |x| nach Pre-Gain, pro Kanal, im Basisband gerechnet):
    Attack 40 ms, Release 900 ms  ->  E = clamp(env, 0, 1)
h = taHeat                                     // 0..1

Arbeitspunkt:
    b0 = (taBias - 0.5) * 0.4
    b  = b0 - 0.35 * h * E                     // driftet unter Last negativ

Asymmetrischer Shaper:
    p_pos = 1.5
    p_neg = max(1.2, 4.0 - 2.0 * h * E)        // Knie weicht mit der Hitze auf
    f(u)  = u / pow(1 + pow(|u|, p), 1/p)      // p = (u >= 0 ? p_pos : p_neg)

Class A (Single-Ended):
    y = f(x + b) - f(b)                        // am Arbeitspunkt DC-kompensiert

Class AB (Gegentakt, gerade Harmonische heben sich auf):
    xo = 0.06 * (1 - taBias)                   // Crossover-Versatz, kalt = Kerbe
    y  = 0.5 * ( f(x + b + xo) - f(-x + b + xo) )

Sag (Versorgungseinbruch -> Kompression, "Bloom"):
    y *= 1 / (1 + 1.5 * h * E)

DC-Blocker: Hochpass 1. Ordnung @ 20 Hz  (entspricht dem Koppelkondensator)
Tone: Tilt-EQ um 1 kHz, ±6 dB (High-Shelf +g/2, Low-Shelf −g/2)
Auto-Gain: Kleinsignal-Steigung f'(b) numerisch bestimmen und herausnormieren,
           damit Heat und Bias den Klang ändern und nicht die Lautstärke.
```
Kein Mix-Regler in diesem Modus (Platz 2 ist Bias), kein Master (Auto-Gain).

**Richtung des Tone-Reglers — korrigiert am 08.09.2026.** Die ursprüngliche Vorgabe
(„Low-Shelf +g/2, High-Shelf −g/2") war herum falsch: sie hätte positives Tone *dunkler*
gemacht. Jetzt gilt **High-Shelf +g/2, Low-Shelf −g/2**, also positives Tone = heller,
wie man es von einem Tone-Regler erwartet.

**Gemessen am 08.09.2026** (Sinus 1 kHz @ −6 dBFS, Heat 80 %, Bias 50 %): Class A
liefert h2 = 1.92·10⁻³ bei THD 2.49 %, Class AB drückt dieselbe Harmonische auf
6.46·10⁻⁷, also 70 dB tiefer. Der Rest ist nicht null, weil der Gegentakt nur für
*festen* Arbeitspunkt exakt ungerade ist — die Hüllkurve trägt eine 2f-Restwelligkeit
und moduliert damit den Arbeitspunkt. Ohne Heat verschwindet die Abhängigkeit und h2
fällt auf −139 dB, also auf die `float`-Grenze. Sag bei Heat 100 %: −4.41 dB über
690 ms. Auto-Gain hält den Kleinsignalpegel über 18 Heat/Bias/Class-Kombinationen
innerhalb von 0.03 dB.
VFD zeigt statt Threshold eine simulierte Röhrentemperatur:
`T = 38 + 300 * preGainNorm * (0.5 + 0.5*heat)` in °C — reine Anzeige, kein DSP.

### Modus 4 · Deep Heat
Rekonstruktion des Patcher-Presets **Thermal Clip 1.2** (Outer Lives). Prinzip:
*Detail Preserving Clipper* — δ = Eingang − Clip(Eingang) wird bandbegrenzt und dosiert
in die Summe zurückgeführt.

```
8x Oversampling.

Sub-Pfad (vom Signal nach Pre-Gain):
    subSig  = LP(96 Hz) -> HP(31 Hz) -> LP(790 Hz)      // je 2. Ordnung
    subGain = Tension(tcSub, -15.2)
    xc      = x + subGain * subSig                      // Sub geht VOR den Clipper

Clipper (Kippschalter):
    Hard: c = clamp(xc, ±1)
    Soft: c = fruitySoftClip(xc, thres = 1/127, post = 127/127)

Delta und Gewicht:
    d = xc - c                                          // das abgeschnittene Material
    k = Tension(tcDetail, +18.4) * 1.25

Residuum-Bandpass:
    r = LP(790 Hz, HP(tcLowCut, d))                     // Default: 317 Hz .. 790 Hz

Rekombination:
    y = c + kDeltaSign * k * r        // kDeltaSign = -1.0f  (aus dem Preset gelesen)

Tone-EQ danach:
    High Shelf @ tcLowCut, gain_norm = (-(tcSub) * 4)/8 + 0.5    // Sub 50 % -> -9 dB
    Main Level,            lvl_norm  = (2 * tcSub * tcDetail)/8 + 0.5
    beide über flGainToDb() (§5)

Ausgang:
    fruitySoftClip(thres = 15/127, post = 0.94) -> clamp(±1)
```
`kDeltaSign` **muss eine benannte Konstante sein**. Aus dem Preset ergibt sich −1 (das
Residuum wird subtrahiert, was die Mitten dort absenkt, wo die Clipping-Artefakte sitzen).
Falls der A/B-Vergleich +1 zeigt, ist es eine Zeile.

Resonance und Output des Originals sind nicht übernommen (Defaults 0 bzw. 50 % ≈ neutral).

> **Der Delta-Pfad braucht Pegel.** `d = xc − clip(xc)` ist exakt null, solange das
> Signal unter ±1 bleibt — Detail und Low Cut tun dann gar nichts. Pre-Gain ist damit
> in den Modi 4 und 5 nicht nur Geschmack, sondern der eigentliche Antrieb. Nachgemessen
> am 08.09.2026: bei −3 dBFS Eingang und 0 dB Pre-Gain sind Detail 0 % und 100 %
> **bitidentisch**; mit +12 dB Pre-Gain hebt Detail die 3. Harmonische von 3.71·10⁻¹ auf
> 3.84·10⁻¹. Der Default von +12 dB deckt das ab, aber es ist gut zu wissen, warum
> ein Regler bei leisem Material tot wirkt.

### Modus 5 · Blackout
Rekonstruktion von **Solar Eclipse 1.8** (Outer Lives), umbenannt. Gleiches Delta-Prinzip,
aber nach Polarität getrennt und **über Kreuz** injiziert: das Residuum der positiven
Spitzen landet in der negativen Halbwelle und umgekehrt — erst danach wird geclippt.

```
8x Oversampling.

c = clip(x)                     // Hard: clamp(±1) | Soft: fruitySoftClip(1/127, 1.0)
d = x - c
k = Tension(boDetail, +3.1) * 1.25
r = HP(boLowCut, k * d)         // kein Lowpass in diesem Modus

r_pos = max(r, 0)
r_neg = min(r, 0)

Kette A (negative Ausgangshälfte):
    a = min( colorEQ( min(x, 0) + r_pos ), 0 )      // hart bei -1 begrenzt
Kette B (positive Ausgangshälfte):
    b = max( colorEQ( max(x, 0) + r_neg ), 0 )      // hart bei +1 begrenzt

y = a + b

colorEQ, cr = boCrush (0..1) — in beiden Ketten identisch:
    High Shelf @ 2.73 kHz : gain_norm = cr / 2                 // cr=1 -> 0 dB, cr=0 -> -18 dB
    Low Shelf  @  571 Hz  : gain_norm = 0.165 + cr / 3         // cr=1 -> ~0 dB, cr=0 -> -12 dB
    Main Level            : lvl_norm  = -cr / 3 + 0.83         // cr=1 -> ~0 dB, cr=0 -> +11.9 dB
```
Weniger Crush = dunkler **und lauter** → mehr Clipping in den Ausgangsstufen. Das ist der
eigentliche Charakter des Reglers, nicht nur EQ.

**Gemessen am 08.09.2026:** die drei EQ-Werte treffen die in §4 genannten Zahlen exakt
(Crush 0 %: High-Shelf −18.00 dB, Low-Shelf −12.06 dB, Level +11.88 dB). Wichtig für
das Verständnis: *dunkler* gilt für den **EQ**, nicht für das Ergebnis. Bei Crush 0 %
steigt der RMS von 0.486 auf 0.809, und dieser Pegel treibt die beiden
Halbwellen-Begrenzer — die dabei entstehenden Obertöne überdecken die
Höhenabsenkung deutlich. Isoliert man den EQ (Pegel so klein, dass nichts begrenzt),
fällt das Verhältnis 5 kHz / 1 kHz von 1.000 auf 0.299, der EQ arbeitet also wie
beschrieben. Der hörbare Gesamteindruck bei wenig Crush ist trotzdem *lauter und
rauer*, nicht dumpfer.

Resonance und Output des Originals nicht übernommen. Der Sub-EQ ist im Original nicht mehr
verkabelt und entfällt.

---

### Modus 6 · Wavefold (23.12.2026)
Das Rezept für harte Industrial-Hip-Hop-Drums: Wavefolder auf alle Drums außer der Kick, danach überkomprimieren, bis jeder
Schlag gleich laut ist, die Kick getrennt führen und bei 50–60 Hz anheben. Der Modus macht alle
drei Schritte in einem Gerät. Er bildet kein bestimmtes Plugin nach.

```
x ─┬─ LR8-Hochpass 120 Hz ─ + (1−kick)·Bass ─ ·fold ─ Faltung (8x) ─ DC 10 Hz ─ Tiefpass ─ Squash ─┬─ Decke
   └─ LR8-Tiefpass 120 Hz ─ /Pre-Gain ─ Peak 55 Hz ─ Sättigung ─ ·kick ─ Verzögerung ─────────────┘
```

- `fold` = 0 … +18 dB. Sine: `sin(u)`. Tri: Dreieckfaltung, Identität bis |u| = 1.
- Squash: stereogekoppelt, Attack 1 ms, Release 120 ms, Ziel −6 dBFS, `gain = (Ziel/Hüllkurve)^squash`,
  höchstens +24 dB, unter −60 dBFS nimmt die Anhebung wieder ab.
- Kick: Glocke 55 Hz, Q 0.9, bis +6 dB; das Pre-Gain wird für diesen Weg zurückgerechnet.
- **Fold macht insgesamt kaputter** (Nachtrag, für harte Industrial-Sounds):
  Schieflage bis 0.35 vor der Faltung (gerade Harmonische), Tiefpass 6.5 kHz anteilig, Kick-Sättigung
  mit Drive 1…6. Bei Fold 0 % sind alle drei aus.
- Decke: linear bis 0.8, darüber `tanh` gegen 1.
- Weiche 8. Ordnung, weil 4. Ordnung bei 50 Hz und +18 dB Pre-Gain noch genug Bass in den
  angehobenen Weg ließ, um die Kick um +10.4 statt +6.4 dB zu heben (gemessen).

Gemessen (48 kHz): 1 kHz @ −6 dBFS, +12 dB, Fold 50 %: THD Sine 99 %, Tri 116 %. 50 Hz bei +18 dB Pre-Gain: Kick 100 % → THD 0.04 %, Kick 0 % → der Bass faltet mit. Zwei
Schläge mit 24.1 dB Abstand liegen bei Squash 100 % noch 0.8 dB auseinander. Latenz 65 Samples wie
Modus 3 bis 5.

**Abgleich mit drei Songs.** Gemessen wurden Bandpegel (neun Oktavbänder 30 Hz–16 kHz) und
Spitze-zu-RMS an Ausschnitten von drei Industrial-Hip-Hop-Songs, danach 216
Einstellungen je Testmaterial (künstliche Stampf-Drums, Acid-Synth, Sirene + 808) dagegen gehalten.
Abstand (RMS der Bandpegel in dB + 0.3 × Differenz Spitze/RMS):

| Preset | Material | trocken | mit Preset |
|---|---|---|---|
| Kartoffelstampfer | Stampf-Drums | 10.0 | 4.1 |
| Essigsäure | Acid-Synth | 11.3 | 2.1 |
| Rauchmelder | Sirene + 808 | 3.8 | 3.6 |

Das vergleicht Klangfarbe und Dichte, nicht das Hörerlebnis, und die Songs enthalten Gesang. Bei
*Rauchmelder* bringt der Modus messbar kaum Annäherung, das Material lag schon nah.

**Frei gewählt:** Trennfrequenz, Zeiten, Zielpegel und Regelbereiche.

---

## 5. Hilfsfunktionen (`dsp/FlEmulation.h`)

```cpp
// FL-Tension-Kurve. Reine Reglerkennlinie, kein Klangalgorithmus.
inline float tension (float v, float t) {
    if (std::abs (t) < 1.0e-6f) return v;
    const float k = t / 25.0f;                       // t = ±50 -> k = ±2
    return (1.0f - std::exp (-k * v)) / (1.0f - std::exp (-k));
}

// FL Parametric EQ 2: Frequenz-Parameter 0..1  ->  20 Hz .. 20 kHz
inline float flFreqToHz (float v) { return 20.0f * std::pow (10.0f, 3.0f * v); }
inline float flHzToParam (float f) { return std::log10 (f / 20.0f) / 3.0f; }

// FL Parametric EQ 2: Gain-Parameter 0..1  ->  -18 .. +18 dB, 0.5 = 0 dB
inline float flGainToDb (float g) { return (g - 0.5f) * 36.0f; }

// Fruity Soft Clipper, Näherung. thres/post wie im Original 0..127.
inline float fruitySoftClip (float x, float thres, float post) {
    const float drive = 1.0f + 8.0f * (1.0f - thres / 127.0f);
    return std::tanh (drive * x) / std::tanh (drive) * (post / 127.0f);
}
```

Alle vier sind **an einer Stelle gekapselt**, damit die Verifikation (§6) sie einzeln
korrigieren kann, ohne die Modi anzufassen.

---

## 6. Annahmen — alle sieben offen

**Stand 1.0.0: keine dieser Annahmen wurde verifiziert.** Die Modi 2, 4 und 5 sind
freie Nachbauten, angeregt von *Fruity Fast Dist* (Image-Line) sowie den
Patcher-Presets *Thermal Clip 1.2* und *Solar Eclipse 1.8* (Outer Lives). Sie wurden
weder gehört noch gemessen gegen die Originale. Es wird keine Gleichwertigkeit
behauptet, und es besteht weder Zusammenarbeit mit noch Billigung durch Image-Line
oder Outer Lives.

Diese Punkte sind aus dem Binärformat der `.fst`-Dateien und aus dem Verhalten
abgeleitet, **nicht** aus einer Dokumentation. Sie stehen bewusst gekapselt:

1. `tension()` — die exakte FL-Kurve ist nicht dokumentiert. Fehler hier ändern das
   Regelgefühl, nicht den Klangcharakter.
2. `flGainToDb` — EQ-2-Gain-Bereich als ±18 dB angenommen.
3. `flFreqToHz` — aus den Default-Bandfrequenzen der Presets zurückgerechnet
   (26214/65536 = 0.4 → 317 Hz). Plausibel, weil es genau 20 Hz … 20 kHz aufspannt.
4. `fruitySoftClip` — Kurve und Threshold-Skalierung geraten. Das Original speichert
   `thres = 1/127`, also den Minimalwert; die wörtliche Lesart („Schwelle bei 0.008")
   würde das Signal auslöschen, deshalb die obige Umdeutung als Drive-Regler.

   > **Hier anfangen.** Zwei Messungen deuten darauf hin, dass der Drive zu hoch liegt:
   >
   > - **In Modus 4 verzerrt Soft stärker als Hard**: 40.6 % THD gegen 19.6 % bei
   >   Preset-Defaults. Ein Soft-Clipper sollte milder sein als ein harter.
   > - **Alle drei Presets von Modus 4 landen auf exakt 0.940 Spitzenwert.** Die
   >   Ausgangsstufe rechnet mit Drive 8.06 und bügelt praktisch jedes Signal auf
   >   denselben Pegel; die Presets unterscheiden sich im Charakter, nicht in der
   >   Lautheit.
   >
   > Beides ist mit einem zu heißen `drive` erklärbar. Wer die Verifikation nachholt,
   > prüft diese Annahme zuerst — sie sitzt in `dsp/FlEmulation.h` an einer Stelle und
   > wirkt auf die Modi 4 und 5 gleichzeitig.
5. `kDeltaSign` in Modus 4 — Vorzeichen aus der Stereo-Shaper-Inversion (−100 % L→L)
   gefolgert.
6. Turbo Type A/B — freie Interpretation. Nachgemessen: beide Kurven sind exakt
   ungerade (keine geraden Harmonischen möglich) und unterscheiden sich um +7.2 dB
   Kleinsignal-Verstärkung. Details und Messwerte in §4, Modus 2.
7. **Schreibweise der Fruity-Soft-Clipper-Werte in §4.** §5 erwartet Rohwerte 0..127,
   §4 notiert aber gemischt: `1/127` und `15/127` lesen sich als Rohwert-Bruch,
   `0.94` und `1.0` dagegen als Anteil am Vollausschlag. Als Anteil gelesen sind
   *alle* Werte in §4 stimmig (0.0079 / 1.0 / 0.118 / 0.94), als Rohwert gelesen
   ergäbe `post = 0.94` eine Dämpfung um Faktor 135 und würde das Signal
   auslöschen. Deshalb: **jeder Wert in §4 ist ein Anteil 0..1**, die Modi rechnen
   ihn an der Aufrufstelle über `fl::fullScale` in den Rohwert um, den §5 erwartet.
   Betrifft die Ausgangsstufe von Modus 4 (`post = 0.94` → roh 119.38) und beide
   Clipper-Aufrufe in den Modi 4 und 5.

### Verifikationsplan
Baue ein Vergleichs-Target `MicrowaveCompare`:
1. Erzeuge ein Testsignal (Sinus-Sweep 20 Hz–20 kHz, dazu ein Drum-Loop-Ausschnitt),
   schreibe es als `tests/reference/input.wav`.
2. Ich rendere dieses File in FL Studio durch **Fruity Fast Dist**,
   **Thermal Clip 1.2** und **Solar Eclipse 1.8** mit den Preset-Defaults und lege die
   Ergebnisse als `tests/reference/<name>_fl.wav` ab.
3. Das Target rendert dasselbe Signal durch den jeweiligen Modus und gibt aus:
   Pegel-Differenz in dB, Spektral-Differenz pro Terzband, THD bei 1 kHz.
4. Danach die sechs Annahmen einzeln nachziehen.

Erst wenn Schritt 2 vorliegt, ist der Vergleich möglich — bis dahin sind die Modi
plausible Rekonstruktionen, keine Klone. Bitte in der README so benennen.

**Stand 08.09.2026:** `MicrowaveCompare` ist gebaut und läuft. `tests/reference/input.wav`
liegt bereit (8 s: 1 kHz Sinus für THD, Log-Sweep 20 Hz–20 kHz, 3 s Perkussion). Die
Perkussion ist **synthetisch**, kein echter Drum-Loop — sie liefert nur die Transienten,
an denen sich Clipper unterscheiden, und dient zugleich der Zeitausrichtung.

Zur Ausrichtung: die Kreuzkorrelation läuft auf dem **Perkussions-Abschnitt**, nicht auf
dem Sinus. Ein 1-kHz-Ton wiederholt sich alle 48 Samples, seine Korrelation hätte alle
48 Samples ein gleich hohes Maximum und das Ergebnis wäre Glückssache. Mit einer
künstlich um 137 Samples verzögerten Referenz meldet das Target korrekt +72 — die
eigenen 65 Samples Latenz sind darin bereits verrechnet.

Ohne Referenzdateien läuft das Target sauber durch, meldet welche fehlen und gibt 0
zurück.

---

## 7. GUI-Spec

### Redesign 17.11.2026 — ein Gerät pro Modus (Entscheidung)
Am 17.11.2026 wurde ein komplettes Redesign bei Claude Design gemacht und damit die
Gestaltung entschieden. Es **ersetzt** die bisherige 80er-Mikrowelle mit OpenGL-Garraum
(Phasen 3–6, Stand bis Version 1.1.2; nachzulesen in der Git-Historie dieser Datei).

Quelle: Design-Handoff „Microwave“ —
`UMSETZUNG.md` (Beschreibung), `referenz/*.html` (exakte Werte), `texturen/*.png`.
Die Referenzdateien sind **die verbindliche Vorlage** für Maße, Farben, Verläufe,
Schatten und die Brennformeln.

- Fenster **fest 860 × 480** (die Zoomstufen 100/125/150 % entfallen, das Handoff sagt
  „fest"). Statische Teile werden doppelt aufgelöst gerendert.
- **Jeder Modus ist ein eigenes, realistisch gezeichnetes Gerät.** Wechselt `mode`,
  wechselt das ganze Gerät — Gehäuse, Tür, Bedienfeld, Schriften, Reglerform. Die
  Bedienelemente sitzen überall in derselben senkrechten Spalte rechts.
- Der **Garraum** ist ein gemeinsames Bauteil; nur Innenraum und Kartensymbol wechseln.

| Modus | Gerät | Display | Schriften | Innenraum | Symbol |
|---|---|---|---|---|---|
| 1 Clipper | gebürsteter Edelstahl, schwarze Glastür | cyan LCD `#7FE9FF` | Share Tech Mono, Barlow Condensed | Edelstahl | Quadrat |
| 2 Turbo | Y2K-Silber, Rauchglastür mit Chromrand, Grillspirale | rote LED `#FF3B2B` | Orbitron, Barlow Condensed | Emaille | Dreieck |
| 3 Tube Amp | cremefarbenes Blech, Holzdekor, Alu-Bedienfeld, Zeitschaltuhr | bernstein `#FFB052` | Share Tech Mono, Pacifico (Logo) | Emaille | Kreis |
| 4 Deep Heat | Gastro-Edelstahl mit Nieten, Warnstreifen | oranges VFD `#FFA438` | VT323, Barlow Condensed | Edelstahl | Sechseck |
| 5 Blackout | ausgebrannt, Ruß, gesprungene Scheibe, ein Regler geschmolzen | rot, flackert | Share Tech Mono | schwarz | Querbalken |
| 6 Wavefold | mintgrüne Emaille, Chromrahmen, cremefarbenes Bedienfeld, Bakelitregler (Diner, 50er) | grünes VFD `#9DFFCD` | Share Tech Mono, Pacifico (Logo) | Emaille | Zickzack |

**Gerät 6 kam ohne Handoff dazu** (23.12.2026): die Gestaltung ist eine eigene Ergänzung.

Bedienfeld von oben: Display (Modusname, Statuszeile, `BYP`) · Modus ‹ › mit
`MODUS n / 5` · Zwei-Wege-Schalter · drei kleine Regler · Pre-Gain (Skala 0–30,
Wertbogen; bei Tube Amp eine Zeitschaltuhr, ab 20 rot) · Preset-Auswahl und Bypass.
Reglerwinkel −135° … +135°.

**Pre-Gain am Regler gleichmäßig.** Die Skala im Entwurf ist linear (Zeitschaltuhr: 5 dB je
45°). Der Parameter behält für den Host seine Mitte bei 12 dB; nur der Regler im Editor
läuft linear über 0–30 dB. **Low Cut am Regler rein logarithmisch** (317 Hz bei 40 % des
Drehwegs, wie im Entwurf); der Parameter selbst bleibt unverändert.

### Garraum
Formeln wörtlich aus `Garraum.html` (`renderVals()`), mit `f = preGain / 30`:
`heat = clamp((f−0.33)/0.27)`, `burn = clamp((f−0.60)/0.25)`, `gone = f ≥ 0.85`,
`mid = sin(π·burn)`, `ash = clamp((f−0.80)/0.05)`. Stufen: kalt < 33 % · glüht 33–60 % ·
brennt 60–85 % (fünf Löcher, sechs Brandbuchten vom Rand, hochgebogene Lappen, höchstens
zwölf kleine Flammen auf den Glutkanten) · ab 85 % nur noch Asche mit drei Glutpunkten.

- **Perspektive exakt statt angenähert.** Der Entwurf kippt die Tellerebene per CSS um 71°
  (perspective 720 px, Ursprung 50 % / 20 %). Alles Flache (Teller, Karte, Asche) wird in
  Tellerkoordinaten in ein Bild gezeichnet und pro Bildschirmpixel über die umgekehrte
  Projektion abgetastet; Lappen und Flammen werden als 3D-Punkte projiziert. Das
  Handoff schlug die Näherung „in y mit cos 71° stauchen" vor — die ignoriert die
  Fluchtverkürzung (hinten 0,83, vorn 1,27 bei Ø 320).
- Die Karte wird jedes Bild pro Pixel gebrannt (Löcher, Buchten, Verkohlung, Glutsaum,
  Bräunen, Rußflecken), 264 × 332 Pixel.
- Drehung 40°/s, solange Bypass aus ist. Bei Bypass: Teller steht, Innenlicht aus,
  Garraum 55 % dunkler, Pegelbalken auf 0.
- Der **Pegelbalken folgt wie im Entwurf dem Pre-Gain** (25 + 65 · f Prozent, wackelt
  leicht), nicht dem Ausgangspegel.
- Rein in Software gezeichnet; kein OpenGL mehr.

### Umsetzung
- `gui/Paint.*` — CSS-Nachbau: Verläufe mit CSS-Winkeln (vormultipliziert gemischt wie im
  Browser), elliptische Radialverläufe (`farthest-corner`), Kegelverläufe pro Pixel,
  Mischmodi overlay/screen/multiply/soft-light für die Texturen, Schatten, Text mit
  Zeichenabstand und Leuchten.
- `gui/Devices.*` — die fünf Geräte. Gehäuse, Tür, Bedienfeldgrund, Knopfkörper und feste
  Beschriftung werden **einmal je Modus** in ein Bild gerendert, mit den Texturen.
  Laufend gezeichnet werden nur Zeiger, Bogen, Werte, Display, Schalter und Lampen.
  **Beim Drehen bewegt sich nur der Zeiger** (Tube Amp: der Griff der Zeitschaltuhr).
- `gui/Garraum.*` — der Garraum, deterministisch (Zeit und Drehwinkel als Parameter).
- Timer 30 Hz nur, solange der Teller dreht; bei Bypass steht er.
- Texturen aus dem Handoff als BinaryData (`assets/textures`).

### Typografie
Als BinaryData, alle SIL OFL, Lizenzen in `assets/fonts/`: Barlow Condensed 500/600/700/800,
Share Tech Mono, Orbitron, VT323, Pacifico (Archivo entfällt).
**Orbitron** gibt es im Google-Fonts-Repo nur als variable Schrift; JUCE kann keine
Variationsachsen setzen und Orbitron hat einen reservierten Schriftnamen (kein
umbenanntes Derivat). Die Gewichte 600/800 entstehen deshalb beim Zeichnen durch einen
Konturstrich um Orbitron Regular.

### Designsystem
Bis 1.1.2 nutzte Microwave die Maß-Tokens des gemeinsamen Designsystems
(`design_system_add_tokens`: Radien und Icon-Raster). **Davon passt nach dem Redesign
nichts mehr**: jedes Gerät hat eigene Radien (Gehäuse 14/30/9/6/12, Tür 8/24/5/16/8) und
eigene Pfeile (Tube Amp gefüllte Dreiecke, Deep Heat eckige Kappen). Die Tokens sind
deshalb ausgebaut; das Snapshot-Werkzeug `design_system_add_editor_snapshot` bleibt.

**Sync 27.11.2026 (Designsystem d2b3724):** Die Kopie in `design/` ist per `sync.ps1`
auf den Stand nach den Kit-Lücken gebracht. Dabei kommen die Alu-Dateien
(`AluTheme.h`, `AluLookAndFeel.*`, `AluControls.*`) als reine Kopie mit; Microwave
bindet sie nicht ein (kein `design_system_add`), gebaut wird aus `design/` weiterhin nur
das Snapshot-Werkzeug. Alle 25 Bilder von `MicrowaveShots` (40 Prüfungen) und der Editor-Snapshot
(DE, hell/dunkel) sind vorher und nachher pixelgleich.

**Sync 29.11.2026 (Designsystem 36fedf5, Runde 2):** Wieder nur die Kopie in `design/`
(u. a. Zeilen-Taste, Skalenpunkte, CRLF). Für Microwave ändert sich dadurch nichts:
Editor-Snapshot (DE, hell/dunkel) und alle 25 Bilder von `MicrowaveShots` sind vorher und
nachher pixelgleich.

### Bypass-Taste
Die Taste braucht einen Parameter, den der Editor per Attachment schalten kann. Der
automatische Bypass des VST3-Wrappers ist für den Editor unsichtbar. Deshalb gibt es
seit dem Redesign einen eigenen Parameter `bypass` (hinter den Modi 1 bis 5, alle anderen
IDs unverändert), den `getBypassParameter()` dem Host als seinen Bypass meldet. Der
Prozessor verzögert das trockene Signal um die Latenz der Engine und blendet über
20 ms um; die Engine läuft im Bypass weiter. Folge: Automation, die in alten Projekten
auf dem Wrapper-Bypass (VST3-ID `byps`) lag, zeigt jetzt ins Leere.

### Modus-Umschaltung im GUI

| Position | 1 Clipper | 2 Turbo | 3 Tube Amp | 4 Deep Heat | 5 Blackout | 6 Wavefold |
|---|---|---|---|---|---|---|
| Schalter | Soft / Hard | A / B | A / AB | Hard / Soft | Hard / Soft | Sine / Tri |
| Klein 1 | Thresh | Thres | Heat | Detail | Detail | Fold |
| Klein 2 | Mix | Mix | Bias | Low Cut | Low Cut | Squash |
| Klein 3 | Out | Post | Tone | Sub | Crush | Kick |

Statuszeile wie im Entwurf: `SOFT · +6.0 dB · TH −6.0`, `A · +14.0 dB · THR 50%`,
`A · +20.0 dB · HEAT 50`, `HARD +23.0dB SUB 50%`, `HARD · +27.0 dB · CR 100%`, `SINE · +12.0 dB · FO 45%`.
Presets im Display als Kurzname (`05 SCHNELL`, `12 KERNTEMP`; englisch `05 QUICK`), die Liste zeigt die vollen Namen.

### Sprache Englisch/Deutsch (20.11.2026)
Wie alle FH-Plugins: Englisch Standard, Deutsch wählbar, gemeinsame Einstellung
`%APPDATA%\Faderhaus\settings.json` → `pluginLanguage` (gibt es die Datei noch nicht, wird die des alten Markenordners gelesen; Baustein `PbI18n` als Kopie aus dem FH Kit,
Wörterbuch `source/Strings.cpp`). Übersetzt: Preset-Namen im Menü und beim Host, Kurznamen im Display
(`05 QUICK` / `05 SCHNELL`), `MODE n / 5` / `MODUS n / 5`, Parameternamen beim Host (Mode/Modus,
Curve/Kurve, Type/Typ, Class/Klasse; Fachbegriffe gleich), Screenreader-Titel. Die Gerätebeschriftungen
(Modusnamen, Reglernamen, Statuszeile, Typenschilder) sind Gestaltung und bleiben englisch.
Umschalten: **nur in der Faderhaus-App** (Einstellungen → Plugin-Sprache), seit 26.11.2026 für alle FH-Plugins so
entschieden. Das frühere Untermenü *Language* / *Sprache* im Preset-Menü und der Rechtsklick aufs Gerät sind
entfallen; das Preset-Menü zeigt nur noch die Presets. Offene Fenster folgen einer Änderung der Datei nach
etwa einer Sekunde (Datei-Beobachtung in `PbI18n`, Editor ist `pb::i18n::Listener`). Nach dem Wechsel rendert der Editor die
Gerätebilder neu (`MODE n / 5` steckt im vorgerenderten Bild). `MicrowaveShots` fotografiert immer
Englisch (deterministisch) und die sechs Geräte zusätzlich als `de-*.png`.

---

## 8. Reihenfolge und Definition of Done

**Phase 1 — Projekt und Clipper** — ✅ **erledigt am 08.09.2026**
CMake/JUCE-8-Projekt, Submodule, die vier Formate als Universal Binary, Modus 1 mit
4x-Oversampling und latenzkompensiertem Dry/Wet, APVTS mit Zustand, provisorisches GUI,
Test-Target.

**Phase 2 — Modus-Architektur + Modi 2–5** — ✅ **erledigt am 08.09.2026**
Alle fünf Modi sind umschaltbar; der Wechsel blendet über 20 ms nach einem Vorlauf und
knackt nicht (nachgemessen: kein Sprung über der Steilheit der beteiligten Modi); die
Latenz bleibt über alle Wechsel bei 65 Samples; Modus 1 liefert dieselbe Kurve wie
Phase 1 (Abweichung ≤ 1·10⁻⁵, siehe Nachtrag unten);
`MicrowaveCompare` läuft. 78 von 78 Prüfungen grün.

Nicht Teil der Definition of Done und deshalb offen: die FL-Referenz-WAVs aus §6,
Schritt 2. Ohne sie bleiben die Modi 2, 4 und 5 unverifizierte Rekonstruktionen.

**Phase 3 — GUI-Gehäuse (2D)** — ✅ **erledigt am 08.09.2026**
860×480 mit Panel, VFD, Kippschalter, vier Reglern, korrekten Labels pro Modus und
Resize in drei Stufen. Garraum schwarz, wie vorgesehen. Screenshots aller fünf Modi
liegen in `docs/design/shots/`.

Nachgemessen (`MicrowaveShots`, 18 von 18): die drei Zoomstufen rasten ein und lassen
nichts dazwischen zu; alle Wertformate aus §7 stimmen, einschließlich `1.25 kHz`,
`2 kHz` ohne Nachkommanullen und `COLD`/`HOT` beim Bias.

Zwei Regeln, die die Struktur des Editors bestimmen und beim Weiterbauen gelten:
**kein direkter Parameterzugriff** (alles über Attachments, für die beiden
Choice-Parameter über unsichtbare ComboBoxen als Bindeglied) und **kein Timer** —
alles läuft über Rückrufe.

Vorgemerkt für Phase 4: in den Modi 4 und 5 tun Detail und Low Cut nichts, solange
nichts clippt. Die Garraum-Grafik trägt diese Information ohnehin, eine eigene Anzeige
dafür wurde bewusst nicht gebaut.

**Phase 4 — Garraum (3D)** — ✅ **erledigt am 08.09.2026**

Fertig, wenn: Drehteller dreht bei Signal, Objekt auf dem Teller, Hitze-Dramaturgie inkl.
Asche-Schnitt, Lampe reagiert. Alles erfüllt; abgenommen über den Kontaktbogen
(fünf Modi × 0/30/60/90/98 %). Alles Weitere wäre Politur.

**Steht:** `CavityView` mit OpenGL-3.2-Kontext im Türfenster; Kontext hängt sich nur
an, solange die Komponente sichtbar ist. 30-Hz-Timer, zeitbasierte Animation, hält an,
wenn der Editor zu ist. Der einzige Draht zum Audio-Thread ist ein
`std::atomic<float>` mit dem geglätteten Spitzenwert — relaxed gelesen, keine Locks,
keine Allokation im `processBlock`. Ohne OpenGL bleibt der Garraum schwarz mit
Lampenschein, gezeichnet vom Software-Renderer.

Szene: Garraumkasten aus Edelstahl mit Glimmerplatte und Gitter, Rollenkranz,
Glasteller mit blauem Rand, Lampe rechts oben mit Flackern, Feuerlicht. Drehteller
dreht nur bei Signal, Geschwindigkeit folgt dem Pegel. Auf dem Teller die Sounddatei
(siehe §7), Aschehaufen. Hitze-Dramaturgie vollständig:
Rauch ab 15 %, Flammen ab 50 %, **harter Schnitt zur Asche bei 85 %**, Glut ab 95 %,
alles als additive Sprites. Beleuchtung Blinn-Phong mit Reinhard-Tonemapping.

**Offen — aus der Three.js-Vorlage noch nicht übersetzt:**
- PBR: `MeshPhysicalMaterial` mit Transmission (echtes Glas), Clearcoat, IOR
- PCF-Shadow-Maps und ACES-Tonemapping
- Die prozeduralen Canvas-Texturen der Vorlage über Edelstahlbürstung und Karte hinaus
- `LatheGeometry` für das Tellerprofil, `TubeGeometry` mit Catmull-Rom-Kurven für die
  Nudeln, Vertex-Jitter für unregelmäßige Oberflächen
- Bewegte Details der Vorlage, die am Essen hingen — mit dessen Wegfall gegenstandslos

**Abnahme über den Kontaktbogen.** `MicrowaveCavityShots` rendert den Garraum
**offscreen in ein FBO** fester Größe (960×716, das Doppelte der Garraumfläche),
unabhängig davon ob ein Editor offen ist — ein unsichtbares Fenster dient nur als
Träger des GL-Kontexts. Erzeugt werden 25 Einzelbilder (fünf Modi × 0/30/60/90/98 %
Hitze) plus `kontaktbogen.png` als Raster.

**Deterministisch:** die Szene kennt keine Uhr und keinen Zufall zur Laufzeit; Zeit,
Tellerwinkel, Pegel und alle Parameter kommen von außen, die Startwerte für Körner,
Blasen und Funken hängen an einem festen Seed. Nachgewiesen: zwei getrennte
Prozessläufe liefern **26 von 26 Dateien bitgleich**, und der eingebaute Selbsttest
meldet 0 von 687.360 abweichenden Pixeln.

**Übersetzt aus der Vorlage:** sieben prozedurale Texturen (Stahl, Reis, Papier,
Nudeln, Käse, Brotkrume, Asche mit Rissen), ACES-Tonemapping im Fragment-Shader,
Lathe-Profil für den Teller, Tube-Geometrie für die Nudeln, und die bewegten Details
— Frost taut zwischen 4 % und 32 %, Marshmallows gehen versetzt auf und rösten,
Blasen steigen in der Brühe, Rauch dreht sich beim Aufsteigen.

**Bewusst gefaked** (Entscheidung, 08.09.2026): keine Shadow-Maps, stattdessen
eine weiche dunkle Ellipse als Kontaktschatten; keine Transmission am Glasteller,
stattdessen Alpha plus kräftiges Glanzlicht; kein echtes Clearcoat, stattdessen eine
zweite, engere Specular-Keule.

**Beleuchtung nach dem Mockup** (überarbeitet 08.09.2026): Punktlicht mit decay 2 —
also reines Abstandsquadrat — und endlicher Reichweite 14, Intensität 2.2, Farbe
`#ffb35c`, Position (3.2, 2.85, 0.55). Ambiente `#2a2418` bei 0.55. Die Wände sind
**Metall** (metalness 0.85, roughness 0.55, Albedo `#8f8f8b`, envMapIntensity 0.4) und
damit in dunkler Umgebung überwiegend dunkel, hell nur in der Spiegelung der Lampe.
Diffus mit hellem Albedo ergab vorher ein flaches Beige über den ganzen Garraum. Dazu
das **Lampengitter** als emissive Fläche mit Lochmuster an der rechten Wand — der Punkt,
an dem das Auge das Licht festmacht.

**Zwei Größen statt einer:** `stageAmount` entscheidet, welche Stufe der Dramaturgie
läuft, und hängt **allein am Pre-Gain** — damit liegt der harte Schnitt in jedem Modus
bei derselben Reglerstellung. `heatIntensity` entscheidet, wie heiß es aussieht
(Bräunung, Flammenhöhe, Frost) und nimmt in Modus 3 zusätzlich Heat mit. Vorher war das
eine Größe, und Heat schob den Schnitt in Modus 3 nach oben: bei Drive 0.90 kam 0.675
heraus und blieb unter der Schwelle, der Modus verbrannte nie.

**Asche je Speise:** ein eigener Haufen pro Modus über Radius und Höhe skaliert — die
Reisschale hinterlässt mehr als der Wrap. Vorher war es ein Netz für alle fünf und die
Bilder waren bitgleich.

**Lichtabnahme — korrigiert am 08.09.2026.** Das Mockup setzt `physicallyCorrectLights`
**nicht**, three.js r128 rechnet dort also im Legacy-Modus mit
`att = intensity · max(1 − d/distance, 0)^decay` und **nicht** mit dem Abstandsquadrat.
Der Unterschied ist erheblich: beim Essen (d = 4.32) liefert die physikalische Formel
0.116, die Legacy-Formel 1.052 — neunmal so viel; an der Wand direkt neben der Lampe
umgekehrt fünfmal zu viel. Deshalb saß das Essen vorher im Halbdunkel, während die Wand
ausbrannte. Bei d = distance ist der Wert exakt null, die Ecken bleiben also dunkel.

**Flammen** sind keine radialen Verläufe: die Zunge ist unten am breitesten *und* am
hellsten, läuft nach oben spitz zu und sitzt mit dem Fuß auf der Oberkante des Essens
(je Modus hinterlegt). Sieben Zungen mit versetzten Phasen, Höhen und Breiten. **Rauch**
ist dunkelgrau und im dunklen Garraum fast unsichtbar — sichtbar nur dort, wo ihn das
Feuer von unten anleuchtet.

**Flammen folgen der Grundfläche der Speise** (08.09.2026). Sechzehn Zungen werden auf
Herde verteilt, die je Modus hinterlegt sind: das Reistablett brennt breit und flach über
seine ganze Länge, der Ramen-Becher konzentriert an der Öffnung, die Marshmallows in
**drei getrennten Nestern** über den drei Objekten, die Lasagne über die Fläche der
Schale, die Wraps entlang der beiden Rollen. Dazu kräftige Höhenstreuung und ein wärmerer
Fuß statt eines fast weißen — sonst überstrahlt der Kern das Essen. Vorher war es in
allen fünf Modi derselbe symmetrische Tropfen in der Mitte, und das Essen sah aus wie ein
Kerzenhalter.

**Das Lampengitter sitzt an der Rückwand**, oben rechts bei (2.35, 2.75, −2.58). An der
rechten Wand (x = 3.75) lag es bei NDC x = 1.69, also außerhalb des Bildes — sichtbar war
nur der Lichtkegel, nicht die Quelle. Mit Blechrahmen, damit es als Bauteil liest.

**Es gibt nur eine Lampe.** Was auf dem Kontaktbogen wie ein zweites Leuchtfeld oben
links aussieht, ist der Schein der Nachbarzelle über die 6 px Fuge hinweg.

**`addLathe` mittelt die Normalen** über die angrenzenden Profilabschnitte. Mit einer
flachen Normale je Abschnitt bekam jede Rundung Bänder — sichtbar geworden an den
Marshmallows, die vorher ohnehin aus einem Zylinder mit zwei durchdringenden Tori
bestanden; jetzt sind sie ein einziger Drehkörper.

**Leerlauf:** liegt kein Signal an und brennt nichts, steht die Szene. Die Bildrate
fällt dann von 30 auf 5 Hz, und gezeichnet wird nur, wenn sich Pegel oder ein
Parameter bewegt hat.

**Phase 5a — Werks-Presets und Rauch** — ✅ **erledigt am 08.09.2026**

Fünfzehn Presets, drei pro Modus, jeweils von zurückhaltend über die
Arbeitseinstellung bis extrem. Namen aus der Küchenwelt, in `source/Presets.h` in
Anzeigeeinheiten notiert — dieselbe Tabelle bedient den Processor (über den APVTS) und
den Test (direkt durch die Engine).

| Modus | zurückhaltend | Arbeitseinstellung | extrem |
|---|---|---|---|
| 1 Clipper | Auftauen | Aufwärmen | Verkohlt |
| 2 Turbo | Aufbacken | Schnellstufe | Grillfunktion |
| 3 Tube Amp | Vorheizen | Umluft | Oberhitze |
| 4 Deep Heat | Warmhalten | Kruste | Kerntemperatur |
| 5 Blackout | Spannungsabfall | Sicherung raus | Kurzschluss |
| 6 Wavefold (23.12.2026) | Backpapier | Popcorn | Alufolie |

Dazu in Modus 6: Kartoffelstampfer, Essigsäure, Rauchmelder (§4).

**Abnahmekriterium** bei −12 dBFS Sinus: die Spitze darf 1.0 um höchstens 0.25 dB
überschreiten, und kein Preset darf unter −20 dBFS liegen. Die Toleranz nach oben deckt
das Überschwingen des Rekonstruktionsfilters beim Heruntertakten ab — mathematisch kann
die Summe zweier auf [−1,0] und [0,+1] begrenzter Ketten nicht über 1 gehen.

*Ein Clipper, der Vollaussteuerung erreicht, ist nicht fehlerhaft.* Bei den Modi 4 und 5
ist genau das die Bauart aus dem Preset; abgesichert wird ein versehentlich zu heißes
Preset, nicht bestimmungsgemäße Vollaussteuerung. Gemessen: lautestes *Kurzschluss* mit
+0.18 dBFS, leisestes *Aufwärmen* mit −10.0 dBFS, innerhalb eines Modus mindestens 0.083
Unterschied im Spitzenwert. Alle fünfzehn werden korrekt angewendet und überstehen den
Zustands-Rundlauf über `getStateInformation`/`setStateInformation`.

**Rauch nachgezogen.** Er war auf 0.055 Intensität gedrückt und damit unsichtbar — die
Stufe 15–50 % hatte kein Bild. Jetzt ein weicher grauwarmer Schleier, von der Lampe oben
rechts angeleuchtet (die Helligkeit jedes Ballens hängt an seiner Lage zur Lampe),
sechzehn weit überlappende Ballen statt acht harter. Gemessen im Bereich über dem Essen:
**+13 bis +20 Stufen** zwischen 0 % und 30 %. Dazu greift die Bräunung früher
(`smoothTo(hot, 0.15, 0.55)` statt bis 0.85) und geht ins Warme statt nur ins Dunkle —
das Essen misst bei 30 % **7 bis 16 Stufen dunkler** als bei 0 %.

**Phase 6 — Gehäuse-Nachbesserungen** — ✅ **erledigt am 09.09.2026**
Tür bis an die Gerätekanten mit Öffnungsfuge und Scharnierfalz, Griff auf die Tür mit
zwei tragenden Konsolen, Lochblech über dem Garraum, Bildwinkel als Formel an der
Fensterhöhe. Maße in §7. Der gemeldete Glanzlicht-Fehler bestand in JUCE **nicht** — dort
rotierte schon immer nur der Zeigerpfad; der Fehler saß in der CSS der Vorlage, die die
ganze `.knob`-Ebene drehte. Nachgewiesen statt behauptet (siehe §7).

**Phase 5b — A/B-Vergleich** — ⬜ **bewusst nicht durchgeführt** (Entscheidung 08.09.2026)

Das Projekt wird ohne Verifikation abgeschlossen. Die Modi 2, 4 und 5 sind damit
endgültig **freie Nachbauten**, und alle sieben Annahmen aus §6 bleiben offen. Werkzeug
und Beschreibung bleiben stehen, damit es nachholbar ist.

### So wird es nachgeholt

1. `MicrowaveCompare` einmal bauen und laufen lassen — es schreibt
   `tests/reference/input.wav` (8 s: 1 kHz Sinus für THD, Log-Sweep 20 Hz–20 kHz,
   3 s Perkussion zur Zeitausrichtung).
2. Dieses File in FL Studio durch die drei Vorlagen mit ihren Preset-Defaults rendern
   und daneben ablegen als `fastdist_fl.wav`, `thermalclip_fl.wav`, `blackout_fl.wav`.
   Die Dateinamen tragen bewusst den Namen der **Vorlage**, nicht den unseres Modus.
3. `MicrowaveCompare` erneut laufen lassen. Es richtet die Renderings über den
   Perkussions-Abschnitt aus (die eigene Latenz ist darin verrechnet) und meldet
   Pegeldifferenz, Terzband-Spektrum von 25 Hz bis 20 kHz, THD bei 1 kHz und die
   Kleinsignal-Verstärkung beider Turbo-Typen.
4. Die Annahmen einzeln nachziehen, **Annahme 4 zuerst** — siehe den Kasten dort.

### Falls das Filterüberschwingen später stört

Die Modi 4 und 5 erreichen bauartbedingt Vollaussteuerung, der Rekonstruktionsfilter
schiebt beim Heruntertakten rund +0.2 dB darüber. Die richtige Antwort wäre eine
**finale Sicherheitsbegrenzung nach dem Heruntertakten für alle Modi** — nicht ein
Spielraum in einem einzelnen Modus, der den Pegelvergleich verfälscht. Bewusst nicht
gebaut: das entscheidet sich nach dem A/B-Vergleich.

### Nachtrag 27.10.2026 — Bitgleichheit gegen Phase 1 aufgegeben

**Befund.** Ein frischer Klon des Repos baute fehlerfrei, fiel aber auf 74 von 81
Prüfungen. Der Verdacht auf einen unvollständigen Klon war falsch: nach einem Neubau im
Arbeitsbaum — bei unverändertem Quellcode — fiel auch der auf 74 von 81. Die „81 von 81"
stammten aus einem Testbinary vom 08.09.2026, das unangetastet im `build/` lag.

**Ursache.** Nicht der Code, sondern die Toolchain. Die Referenz `clipper_phase1.bin`
entstand am 08.09.2026; die Command Line Tools wurden am 20.10.2026 auf macOS 27 mit
Apple clang 21 gehoben. Sieben der acht Fälle in Abschnitt (e) wichen danach um
1.2·10⁻⁷ bis 3.8·10⁻⁶ ab — reine Gleitkomma-Rundung, rund −108 dBFS. Der achte Fall
(`mix_null`) blieb exakt null, weil dort nur der Dry-Pfad läuft.

**Entscheidung.** Bitgleichheit über einen Compilerwechsel hinweg ist keine Eigenschaft,
die dieser Code haben kann — das Kriterium hat ein Problem erfunden, wie seinerzeit bei
Annahme 8. Die Grenze liegt jetzt bei **1·10⁻⁵**, Faktor 2.6 über der größten gemessenen
Abweichung. Geprüft wird damit weiterhin, was gemeint war: dass Modus 1 dieselbe Kurve
liefert wie in Phase 1 und die Latenzkompensation stimmt. Der Abschnitt heißt deshalb
nicht mehr „Bitidentität", sondern „Formtreue".

**Was das nicht entwertet.** Die Determinismus-Selbsttests der Capture-Pfade (§7)
vergleichen zwei Läufe **desselben** Binaries und verlangen weiterhin Bitgleichheit —
dort ist die Forderung berechtigt und wird eingehalten.

**Offen: der Wert gilt bisher nur für clang.** Die Grenze 1·10⁻⁵ ist gegen zwei
clang-Versionen auf arm64 geeicht. Ein Windows-Build mit MSVC auf x86-64 bringt eine
andere Vektoreinheit, eine andere FMA-Zusammenfassung und eine andere
Auswertungsreihenfolge mit; die Abweichung gegen die arm64-Referenz kann dort größer
ausfallen. Das wäre derselbe Befund, nicht ein neuer Fehler — die Grenze wird dann neu
entschieden, sobald eine Messung von dort vorliegt.
