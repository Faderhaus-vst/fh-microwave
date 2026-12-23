/*
    Messende Tests fuer die Signalkette. Kein Framework - der Rueckgabewert von
    main() ist das Ergebnis, jede Pruefung druckt ihre gemessene Zahl.
*/

#include <juce_dsp/juce_dsp.h>
#include "DistortionEngine.h"
#include "dsp/FlEmulation.h"
#include "dsp/ToneStack.h"
#include "Presets.h"
#include "modes/WavefoldMode.h"
#include "ReferenceCases.h"

#include <cmath>
#include <cstdio>
#include <vector>

namespace
{
constexpr double sampleRate  = 48000.0;
constexpr int    blockSize   = 512;
constexpr int    numFrames   = 48000;   // 1 s
constexpr int    numChannels = 2;

int failures = 0;
int checks   = 0;

void check (bool ok, const char* name, double measured, const char* unit, double limit)
{
    ++checks;

    if (! ok)
        ++failures;

    std::printf ("  [%s] %-46s  gemessen = %-12.3e %s (Grenze %.3e)\n",
                 ok ? "OK  " : "FAIL", name, measured, unit, limit);
}

ModeParams clipperParams (float preDb, float thrDb, float mix, float outDb, int curve)
{
    ModeParams p;
    p.mode            = (int) Mode::clipper;
    p.preGainDb       = preDb;
    p.clipThresholdDb = thrDb;
    p.clipMix         = mix;
    p.clipOutputDb    = outDb;
    p.clipCurve       = curve;
    return p;
}

juce::AudioBuffer<float> makeSine (float amplitude, double frequency)
{
    juce::AudioBuffer<float> b (numChannels, numFrames);

    for (int ch = 0; ch < numChannels; ++ch)
        for (int n = 0; n < numFrames; ++n)
            b.setSample (ch, n, amplitude * (float) std::sin (2.0 * juce::MathConstants<double>::pi
                                                              * frequency * (double) n / sampleRate));

    return b;
}

struct Run
{
    juce::AudioBuffer<float> output;
    int latency = 0;
};

Run runEngine (const juce::AudioBuffer<float>& input, const ModeParams& p)
{
    DistortionEngine engine;
    engine.prepare (sampleRate, blockSize, numChannels);
    engine.setParameters (p, true);

    Run run;
    run.latency = engine.getLatencySamples();
    run.output.makeCopyOf (input);

    juce::AudioBuffer<float> scratch (numChannels, blockSize);

    for (int start = 0; start < numFrames; start += blockSize)
    {
        const int n = juce::jmin (blockSize, numFrames - start);

        juce::AudioBuffer<float> view (scratch.getArrayOfWritePointers(), numChannels, n);

        for (int ch = 0; ch < numChannels; ++ch)
            view.copyFrom (ch, 0, run.output, ch, start, n);

        engine.process (view);

        for (int ch = 0; ch < numChannels; ++ch)
            run.output.copyFrom (ch, start, view, ch, 0, n);
    }

    return run;
}

double maxAlignedError (const juce::AudioBuffer<float>& out,
                        const juce::AudioBuffer<float>& ref,
                        int latency)
{
    double worst = 0.0;
    const int guard = 2048;

    for (int ch = 0; ch < numChannels; ++ch)
        for (int n = latency + guard; n < numFrames; ++n)
            worst = juce::jmax (worst, (double) std::abs (out.getSample (ch, n)
                                                          - ref.getSample (ch, n - latency)));

    return worst;
}

double maxAbs (const juce::AudioBuffer<float>& b, int from)
{
    double worst = 0.0;

    for (int ch = 0; ch < numChannels; ++ch)
        for (int n = from; n < numFrames; ++n)
            worst = juce::jmax (worst, (double) std::abs (b.getSample (ch, n)));

    return worst;
}

/** Groesster Sprung von Sample zu Sample - das Mass fuer ein Knacken. */
double maxStep (const juce::AudioBuffer<float>& b, int from, int to)
{
    double worst = 0.0;

    for (int ch = 0; ch < numChannels; ++ch)
        for (int n = juce::jmax (1, from); n < to; ++n)
            worst = juce::jmax (worst, (double) std::abs (b.getSample (ch, n)
                                                          - b.getSample (ch, n - 1)));

    return worst;
}

/** Betrag der Uebertragungsfunktion eines Biquads in dB - analytisch, exakt. */
double biquadMagnitudeDb (const BiquadCoeffs& c, double freqHz, double sr)
{
    const auto w  = 2.0 * juce::MathConstants<double>::pi * freqHz / sr;
    const auto c1 = std::cos (w),  s1 = std::sin (w);
    const auto c2 = std::cos (2 * w), s2 = std::sin (2 * w);

    const auto numRe = c.b0 + c.b1 * c1 + c.b2 * c2;
    const auto numIm =      - c.b1 * s1 - c.b2 * s2;
    const auto denRe = 1.0  + c.a1 * c1 + c.a2 * c2;
    const auto denIm =      - c.a1 * s1 - c.a2 * s2;

    const auto num = std::sqrt (numRe * numRe + numIm * numIm);
    const auto den = std::sqrt (denRe * denRe + denIm * denIm);

    return 20.0 * std::log10 (juce::jmax (1.0e-12, num / den));
}

/** Amplitude bei einer Frequenz, per DFT ueber ein ganzzahliges Vielfaches der Periode. */
double toneAmplitude (const juce::AudioBuffer<float>& b, int channel,
                      double freqHz, int from, int count, double sr)
{
    double re = 0.0, im = 0.0;

    for (int i = 0; i < count; ++i)
    {
        const auto x = (double) b.getSample (channel, from + i);
        const auto w = 2.0 * juce::MathConstants<double>::pi * freqHz * i / sr;

        re += x * std::cos (w);
        im -= x * std::sin (w);
    }

    return 2.0 * std::sqrt (re * re + im * im) / count;
}

/** Klirrfaktor aus den Harmonischen 2..10, bezogen auf die Grundwelle. */
double thdPercent (const juce::AudioBuffer<float>& b, int channel,
                   double fundamental, int from, int count, double sr)
{
    const auto h1 = toneAmplitude (b, channel, fundamental, from, count, sr);

    if (h1 < 1.0e-9)
        return 0.0;

    double sum = 0.0;

    for (int h = 2; h <= 10; ++h)
    {
        const auto f = fundamental * h;

        if (f >= sr * 0.5)
            break;

        const auto a = toneAmplitude (b, channel, f, from, count, sr);
        sum += a * a;
    }

    return 100.0 * std::sqrt (sum) / h1;
}

/** Effektivwert ueber ein Fenster. */
double rms (const juce::AudioBuffer<float>& b, int channel, int from, int count)
{
    double sum = 0.0;

    for (int i = 0; i < count; ++i)
    {
        const auto x = (double) b.getSample (channel, from + i);
        sum += x * x;
    }

    return std::sqrt (sum / juce::jmax (1, count));
}

/** Effektivwert, Kurzform fuer die Preset-Tabelle. */
double rms_ (const juce::AudioBuffer<float>& b, int channel, int from, int count)
{
    return rms (b, channel, from, count);
}

/** Mittelwert - zeigt, ob ein Gleichanteil uebrig bleibt. */
double mean (const juce::AudioBuffer<float>& b, int channel, int from, int count)
{
    double sum = 0.0;

    for (int i = 0; i < count; ++i)
        sum += (double) b.getSample (channel, from + i);

    return sum / juce::jmax (1, count);
}

/** Sucht NaN und Inf - bei pow() und tanh() lohnt der Blick. */
bool isFinite (const juce::AudioBuffer<float>& b)
{
    for (int ch = 0; ch < b.getNumChannels(); ++ch)
        for (int n = 0; n < b.getNumSamples(); ++n)
            if (! std::isfinite (b.getSample (ch, n)))
                return false;

    return true;
}
} // namespace



// ---------------------------------------------------------------------------
// Formtreue gegen den eingefrorenen Phase-1-Buffer
//
// Frueher verlangte dieser Abschnitt Bitgleichheit (Grenze exakt 0). Das hat
// genau so lange gehalten, wie derselbe Compiler die Referenz und den Test
// uebersetzt hat: die Referenz entstand am 8. September 2026 unter Apple clang
// der macOS-26-Reihe, und mit den Command Line Tools vom 20. Oktober 2026
// (macOS 27, Apple clang 21) wichen sieben der acht Faelle um 1.2e-07 bis
// 3.8e-06 ab - reine Gleitkomma-Rundung, rund -108 dBFS, nichts davon hoerbar.
//
// Bitgleichheit ueber einen Toolchain-Wechsel hinweg ist keine Eigenschaft, die
// dieser Code haben kann. Geprueft wird deshalb, was gemeint war: dass Modus 1
// dieselbe Kurve liefert wie in Phase 1 und die Latenzkompensation stimmt.
// Die Grenze liegt bei 1e-05, also Faktor 2.6 ueber der groessten gemessenen
// Abweichung - weit genug fuer Rundung, eng genug fuer echte Regressionen.
// ---------------------------------------------------------------------------
static constexpr double phase1Tolerance = 1.0e-5;

static void runPhase1Comparison()
{
    const juce::File file = juce::File (juce::String (MICROWAVE_REFERENCE_DIR)).getChildFile ("clipper_phase1.bin");

    std::printf ("\n(e) Formtreue gegen den Phase-1-Clipper (Grenze %.0e)\n", phase1Tolerance);

    juce::FileInputStream in (file);

    if (! in.openedOk())
    {
        std::printf ("  [FAIL] Referenzdatei nicht lesbar: %s\n", file.getFullPathName().toRawUTF8());
        ++checks; ++failures;
        return;
    }

    const int magic  = in.readInt();
    const int cases  = in.readInt();
    const int chans  = in.readInt();
    const int frames = in.readInt();

    if (magic != ref::fileMagic || cases != ref::numCases
        || chans != ref::numChannels || frames != ref::framesPerCase)
    {
        std::printf ("  [FAIL] Referenzdatei passt nicht zu ReferenceCases.h\n");
        ++checks; ++failures;
        return;
    }

    std::vector<float> stored ((size_t) (cases * frames * chans));

    for (auto& v : stored)
        v = in.readFloat();

    for (int ci = 0; ci < ref::numCases; ++ci)
    {
        const auto& c = ref::cases[ci];

        juce::AudioBuffer<float> buffer (ref::numChannels, ref::framesPerCase);

        for (int ch = 0; ch < ref::numChannels; ++ch)
            for (int n = 0; n < ref::framesPerCase; ++n)
                buffer.setSample (ch, n, ref::sampleAt (c.signal, ch, n));

        DistortionEngine engine;
        engine.prepare (ref::sampleRate, ref::blockSize, ref::numChannels);

        const auto pStart = clipperParams (c.preGainDb,  c.thresholdDb,  c.mix,  c.outputDb,  c.curve);
        const auto pEnd   = clipperParams (c.preGainDb2, c.thresholdDb2, c.mix2, c.outputDb2, c.curve2);

        engine.setParameters (pStart, true);

        // Versatz gegen die Referenz: um so viel liegt die Engine heute spaeter
        // als beim Rendern der Referenz. Kommen die 8x-Modi dazu, waechst der
        // Wert - verglichen wird trotzdem Sample fuer Sample, nur eben gegen
        // phase1Tolerance statt gegen null.
        const int offset = engine.getLatencySamples() - ref::refLatency;
        jassert (offset >= 0);

        juce::AudioBuffer<float> scratch (ref::numChannels, ref::blockSize);

        for (int start = 0; start < ref::framesPerCase; start += ref::blockSize)
        {
            const int n = juce::jmin (ref::blockSize, ref::framesPerCase - start);

            if (start == ref::rampAtSample)
                engine.setParameters (pEnd, false);

            juce::AudioBuffer<float> view (scratch.getArrayOfWritePointers(), ref::numChannels, n);

            for (int ch = 0; ch < ref::numChannels; ++ch)
                view.copyFrom (ch, 0, buffer, ch, start, n);

            engine.process (view);

            for (int ch = 0; ch < ref::numChannels; ++ch)
                buffer.copyFrom (ch, start, view, ch, 0, n);
        }

        // Ein Kurvenwechsel blendet jetzt ueber 20 ms statt hart umzuschalten.
        // Das ist eine gewollte Aenderung, also gilt der Vergleich dort nur
        // bis zum Umschaltpunkt.
        const bool  curveChanges = c.curve != c.curve2;
        const int   compareTo    = curveChanges ? ref::rampAtSample
                                                : ref::framesPerCase - offset;

        double worst = 0.0;

        for (int n = 0; n < compareTo; ++n)
        {
            for (int ch = 0; ch < ref::numChannels; ++ch)
            {
                const auto idx = (size_t) (((ci * ref::framesPerCase) + n) * ref::numChannels + ch);
                const auto got = buffer.getSample (ch, n + offset);

                worst = juce::jmax (worst, (double) std::abs (got - stored[idx]));
            }
        }

        char name[80];
        std::snprintf (name, sizeof (name), "%s%s%s", c.name,
                       curveChanges ? " (bis zum Wechsel)" : "",
                       offset > 0 ? " [versetzt]" : "");
        check (worst <= phase1Tolerance, name, worst, "", phase1Tolerance);
    }
}

int main()
{
    std::printf ("\nMicrowave DSP-Tests  (%.0f Hz, Bloecke a %d Samples, %d Kanaele)\n\n",
                 sampleRate, blockSize, numChannels);

    // (a) Threshold 0 dB + Pre-Gain 0 dB -> Signal geht unveraendert durch.
    {
        const auto input = makeSine (0.5f, 997.0);
        const auto run   = runEngine (input, clipperParams (0.0f, 0.0f, 1.0f, 0.0f, 1));
        const auto err   = maxAlignedError (run.output, input, run.latency);

        std::printf ("(a) Durchlass bei 0 dB / 0 dB      Latenz = %d Samples\n", run.latency);
        check (err < 1.0e-3, "Abweichung vom Eingangssignal", err, "", 1.0e-3);
    }

    // (b) Hard-Clip begrenzt tatsaechlich auf T.
    {
        const auto input = makeSine (1.0f, 220.0);
        const auto p     = clipperParams (12.0f, -6.0f, 1.0f, 0.0f, 1);
        const auto T     = (double) juce::Decibels::decibelsToGain (p.clipThresholdDb);
        const auto run   = runEngine (input, p);
        const auto peak  = maxAbs (run.output, run.latency + 2048);

        std::printf ("\n(b) Hard-Clip bei T = %.6f (%.1f dB)\n", T, (double) p.clipThresholdDb);
        check (peak <= T * 1.05, "Spitzenwert am Ausgang", peak, "(T=0.501187)", T * 1.05);
        check (peak >= T * 0.95, "Clipper greift wirklich", peak, "(T=0.501187)", T * 0.95);
    }

    // (c) Mix 0 % liefert exakt das Dry-Signal.
    {
        const auto input  = makeSine (0.7f, 440.0);
        const auto p      = clipperParams (12.0f, -30.0f, 0.0f, -3.0f, 0);
        const auto preLin = juce::Decibels::decibelsToGain (p.preGainDb);
        const auto outLin = juce::Decibels::decibelsToGain (p.clipOutputDb);

        juce::AudioBuffer<float> reference (numChannels, numFrames);

        for (int ch = 0; ch < numChannels; ++ch)
            for (int n = 0; n < numFrames; ++n)
                reference.setSample (ch, n, (input.getSample (ch, n) * preLin) * outLin);

        const auto run = runEngine (input, p);
        const auto err = maxAlignedError (run.output, reference, run.latency);

        std::printf ("\n(c) Mix 0 %% = reines Dry-Signal\n");
        check (err < 1.0e-6, "Nullsumme gegen Dry-Referenz", err, "", 1.0e-6);
    }

    // (d) Soft-Modus bleibt bei kleinen Pegeln praktisch linear.
    {
        const auto input = makeSine (0.01f, 997.0);
        const auto run   = runEngine (input, clipperParams (0.0f, 0.0f, 1.0f, 0.0f, 0));
        const auto err   = maxAlignedError (run.output, input, run.latency);

        std::printf ("\n(d) Soft-Kurve bei kleinem Pegel (Amplitude 0.01)\n");
        check (err < 1.0e-4, "Abweichung von der Geraden", err, "", 1.0e-4);
    }

    // (e) Formtreue gegen Phase 1
    runPhase1Comparison();

    // (f) Moduswechsel: konstante Latenz, kein Knacken
    {
        const auto input = makeSine (0.5f, 220.0);

        DistortionEngine engine;
        engine.prepare (sampleRate, blockSize, numChannels);

        auto p = clipperParams (18.0f, -12.0f, 1.0f, 0.0f, 1);
        engine.setParameters (p, true);

        const int latencyBefore = engine.getLatencySamples();

        juce::AudioBuffer<float> out;
        out.makeCopyOf (input);

        juce::AudioBuffer<float> scratch (numChannels, blockSize);
        const int switchAt = 24576;

        for (int start = 0; start < numFrames; start += blockSize)
        {
            const int n = juce::jmin (blockSize, numFrames - start);

            if (start == switchAt)
            {
                p.mode = (int) Mode::fastDist;
                engine.setParameters (p, false);
            }

            juce::AudioBuffer<float> view (scratch.getArrayOfWritePointers(), numChannels, n);

            for (int ch = 0; ch < numChannels; ++ch)
                view.copyFrom (ch, 0, out, ch, start, n);

            engine.process (view);

            for (int ch = 0; ch < numChannels; ++ch)
                out.copyFrom (ch, start, view, ch, 0, n);
        }

        const int latencyAfter = engine.getLatencySamples();

        // Referenz: der groesste Sprung im ungestoerten Betrieb davor
        // Beide Modi haben ihre eigene Steilheit. Ein Knacken waere ein Sprung,
        // der ueber dem liegt, was BEIDE im eingeschwungenen Betrieb erzeugen -
        // gegen nur den alten Modus zu messen bestraft jeden haerteren Nachfolger.
        const auto stepBefore = maxStep (out, 4096, switchAt - 1024);
        const auto stepAfter  = maxStep (out, switchAt + 8192, numFrames);
        const auto stepQuiet  = juce::jmax (stepBefore, stepAfter);
        const auto stepSwitch = maxStep (out, switchAt - 64, switchAt + 4096);

        std::printf ("\n(f) Moduswechsel Clipper -> Turbo bei Sample %d\n", switchAt);
        std::printf ("      Steilheit davor %.3e, danach %.3e\n", stepBefore, stepAfter);
        check (latencyAfter == latencyBefore, "Latenz bleibt konstant",
               (double) latencyAfter, "Samples", (double) latencyBefore);
        check (stepSwitch <= stepQuiet * 1.5, "Kein Sprung ueber dem Normalbetrieb",
               stepSwitch, "", stepQuiet * 1.5);
        check (! engine.isSwitching(), "Wechsel ist abgeschlossen", 0.0, "", 0.0);
    }

    // (g) Kurvenwechsel im Clipper knackt nicht
    {
        const auto input = makeSine (0.8f, 220.0);

        DistortionEngine engine;
        engine.prepare (sampleRate, blockSize, numChannels);

        auto p = clipperParams (18.0f, -12.0f, 1.0f, 0.0f, 0);
        engine.setParameters (p, true);

        juce::AudioBuffer<float> out;
        out.makeCopyOf (input);

        juce::AudioBuffer<float> scratch (numChannels, blockSize);
        const int switchAt = 24576;

        for (int start = 0; start < numFrames; start += blockSize)
        {
            const int n = juce::jmin (blockSize, numFrames - start);

            if (start == switchAt)
            {
                p.clipCurve = 1;
                engine.setParameters (p, false);
            }

            juce::AudioBuffer<float> view (scratch.getArrayOfWritePointers(), numChannels, n);

            for (int ch = 0; ch < numChannels; ++ch)
                view.copyFrom (ch, 0, out, ch, start, n);

            engine.process (view);

            for (int ch = 0; ch < numChannels; ++ch)
                out.copyFrom (ch, start, view, ch, 0, n);
        }

        const auto stepQuiet  = juce::jmax (maxStep (out, 4096, switchAt - 1024),
                                            maxStep (out, switchAt + 8192, numFrames));
        const auto stepSwitch = maxStep (out, switchAt - 64, switchAt + 4096);

        std::printf ("\n(g) Kurvenwechsel Soft -> Hard bei Sample %d\n", switchAt);
        check (stepSwitch <= stepQuiet * 1.5, "Kein Sprung ueber dem Normalbetrieb",
               stepSwitch, "", stepQuiet * 1.5);
    }

    // -----------------------------------------------------------------------
    // (h) FlEmulation - die Mappings aus SPEC §5
    // -----------------------------------------------------------------------
    {
        std::printf ("\n(h) FlEmulation: Mappings und Tension\n");

        double worstRoundTrip = 0.0;

        for (int i = 0; i <= 1000; ++i)
        {
            const auto v   = (float) i / 1000.0f;
            const auto back = fl::flHzToParam (fl::flFreqToHz (v));
            worstRoundTrip = juce::jmax (worstRoundTrip, (double) std::abs (back - v));
        }

        check (worstRoundTrip < 1.0e-6, "Frequenz hin und zurueck", worstRoundTrip, "", 1.0e-6);

        const auto fLow  = (double) fl::flFreqToHz (0.0f);
        const auto fHigh = (double) fl::flFreqToHz (1.0f);
        check (std::abs (fLow - 20.0) < 1.0e-3,     "flFreqToHz(0) = 20 Hz",    fLow,  "Hz", 20.0);
        check (std::abs (fHigh - 20000.0) < 1.0e-1, "flFreqToHz(1) = 20 kHz",   fHigh, "Hz", 20000.0);

        // Der Default 317 Hz aus den Presets entspricht Parameter 26214/65536.
        const auto fDefault = (double) fl::flFreqToHz (26214.0f / 65536.0f);
        check (std::abs (fDefault - 317.0) < 1.0, "Preset-Default 0.4 -> 317 Hz", fDefault, "Hz", 317.0);

        const auto g0 = (double) fl::flGainToDb (0.5f);
        check (g0 == 0.0, "flGainToDb(0.5) = 0 dB", g0, "dB", 0.0);
        check (std::abs ((double) fl::flGainToDb (0.0f) + 18.0) < 1.0e-4, "flGainToDb(0) = -18 dB",
               (double) fl::flGainToDb (0.0f), "dB", -18.0);
        check (std::abs ((double) fl::flGainToDb (1.0f) - 18.0) < 1.0e-4, "flGainToDb(1) = +18 dB",
               (double) fl::flGainToDb (1.0f), "dB", 18.0);

        // Tension(v, 0) muss v unveraendert zurueckgeben - exakt, nicht ungefaehr.
        double worstIdentity = 0.0;

        for (int i = 0; i <= 1000; ++i)
        {
            const auto v = (float) i / 1000.0f;
            worstIdentity = juce::jmax (worstIdentity, (double) std::abs (fl::tension (v, 0.0f) - v));
        }

        check (worstIdentity == 0.0, "Tension(v, 0) = v", worstIdentity, "", 0.0);

        // Monotonie fuer beide Vorzeichen und die Endpunkte
        bool   monotone   = true;
        double worstEnds  = 0.0;

        for (float t : { -50.0f, -18.4f, -3.1f, 3.1f, 15.2f, 18.4f, 50.0f })
        {
            float previous = fl::tension (0.0f, t);
            worstEnds = juce::jmax (worstEnds, (double) std::abs (previous));

            for (int i = 1; i <= 1000; ++i)
            {
                const auto v   = (float) i / 1000.0f;
                const auto now = fl::tension (v, t);

                if (now < previous - 1.0e-7f)
                    monotone = false;

                previous = now;
            }

            worstEnds = juce::jmax (worstEnds, (double) std::abs (previous - 1.0f));
        }

        check (monotone, "Tension ist monoton steigend", monotone ? 0.0 : 1.0, "", 0.0);
        check (worstEnds < 1.0e-6, "Tension haelt 0 und 1 fest", worstEnds, "", 1.0e-6);
    }

    // -----------------------------------------------------------------------
    // (i) Biquad und ToneStack
    // -----------------------------------------------------------------------
    {
        std::printf ("\n(i) Biquad: Frequenzgang und Kanaltrennung\n");

        const auto ls = biquad::lowShelf (sampleRate, 500.0f, 9.0f);
        check (std::abs (biquadMagnitudeDb (ls, 1.0, sampleRate) - 9.0) < 0.2,
               "Low-Shelf +9 dB bei DC", biquadMagnitudeDb (ls, 1.0, sampleRate), "dB", 9.0);
        check (std::abs (biquadMagnitudeDb (ls, 23000.0, sampleRate)) < 0.2,
               "Low-Shelf neutral oben", biquadMagnitudeDb (ls, 23000.0, sampleRate), "dB", 0.0);

        const auto hs = biquad::highShelf (sampleRate, 2730.0f, -12.0f);
        check (std::abs (biquadMagnitudeDb (hs, 23000.0, sampleRate) + 12.0) < 0.2,
               "High-Shelf -12 dB oben", biquadMagnitudeDb (hs, 23000.0, sampleRate), "dB", -12.0);
        check (std::abs (biquadMagnitudeDb (hs, 1.0, sampleRate)) < 0.2,
               "High-Shelf neutral bei DC", biquadMagnitudeDb (hs, 1.0, sampleRate), "dB", 0.0);

        const auto lp = biquad::lowPass (sampleRate, 790.0f);
        check (std::abs (biquadMagnitudeDb (lp, 1.0, sampleRate)) < 0.05,
               "Tiefpass neutral bei DC", biquadMagnitudeDb (lp, 1.0, sampleRate), "dB", 0.0);
        check (std::abs (biquadMagnitudeDb (lp, 790.0, sampleRate) + 3.01) < 0.2,
               "Tiefpass -3 dB an der Eckfrequenz", biquadMagnitudeDb (lp, 790.0, sampleRate), "dB", -3.01);

        const auto hp = biquad::highPass (sampleRate, 317.0f);
        check (std::abs (biquadMagnitudeDb (hp, 317.0, sampleRate) + 3.01) < 0.2,
               "Hochpass -3 dB an der Eckfrequenz", biquadMagnitudeDb (hp, 317.0, sampleRate), "dB", -3.01);

        // Tilt: unten +g/2, oben -g/2
        const auto tiltLow  = biquad::lowShelf  (sampleRate, 1000.0f,  3.0f);
        const auto tiltHigh = biquad::highShelf (sampleRate, 1000.0f, -3.0f);
        const auto tiltDc   = biquadMagnitudeDb (tiltLow, 1.0, sampleRate)
                            + biquadMagnitudeDb (tiltHigh, 1.0, sampleRate);
        const auto tiltNyq  = biquadMagnitudeDb (tiltLow, 23000.0, sampleRate)
                            + biquadMagnitudeDb (tiltHigh, 23000.0, sampleRate);

        check (std::abs (tiltDc - 3.0) < 0.3,  "Tilt +6 dB: unten +3 dB", tiltDc,  "dB",  3.0);
        check (std::abs (tiltNyq + 3.0) < 0.3, "Tilt +6 dB: oben -3 dB",  tiltNyq, "dB", -3.0);

        // Kanaltrennung: was auf Kanal 1 passiert, darf Kanal 0 nicht erreichen.
        BiquadFilter filter;
        filter.prepare (2);
        filter.setCoeffs (biquad::lowPass (sampleRate, 500.0f));

        BiquadFilter single;
        single.prepare (1);
        single.setCoeffs (biquad::lowPass (sampleRate, 500.0f));

        double worstLeak = 0.0;

        for (int n = 0; n < 4096; ++n)
        {
            const auto x = (float) std::sin (2.0 * juce::MathConstants<double>::pi * 440.0 * n / sampleRate);

            const auto both = filter.processSample (0, x);
            filter.processSample (1, x * 17.0f);          // Kanal 1 mit voellig anderem Pegel
            const auto alone = single.processSample (0, x);

            worstLeak = juce::jmax (worstLeak, (double) std::abs (both - alone));
        }

        check (worstLeak == 0.0, "Kanal 1 faerbt nicht auf Kanal 0 ab", worstLeak, "", 0.0);
    }

    // -----------------------------------------------------------------------
    // (j) Modus 2 · Turbo
    // -----------------------------------------------------------------------
    {
        std::printf ("\n(j) Turbo\n");

        const auto input = makeSine (0.5f, 1000.0);
        const int  from  = 8192;
        const int  count = 48 * 200;          // 200 volle Perioden bei 1 kHz

        const float T = 1.0f - 0.95f * 0.5f;
        const float k = 0.5f + 3.5f * 0.5f;

        auto fdParams = [] (float thres, float mix, float post, int type)
        {
            ModeParams p;
            p.mode      = (int) Mode::fastDist;
            p.preGainDb = 0.0f;
            p.fdThres   = thres;
            p.fdMix     = mix;
            p.fdPost    = post;
            p.fdType    = type;
            return p;
        };

        // Klirrfaktor beider Typen bei mittlerem Thres
        const auto runA = runEngine (input, fdParams (0.5f, 1.0f, 1.0f, 0));
        const auto runB = runEngine (input, fdParams (0.5f, 1.0f, 1.0f, 1));

        const auto thdA = thdPercent (runA.output, 0, 1000.0, from, count, sampleRate);
        const auto thdB = thdPercent (runB.output, 0, 1000.0, from, count, sampleRate);

        // Gerade Harmonische verschwinden bei symmetrischen Kurven, ungerade nicht.
        const auto h2A = toneAmplitude (runA.output, 0, 2000.0, from, count, sampleRate);
        const auto h3A = toneAmplitude (runA.output, 0, 3000.0, from, count, sampleRate);
        const auto h3B = toneAmplitude (runB.output, 0, 3000.0, from, count, sampleRate);

        const auto h2B = toneAmplitude (runB.output, 0, 2000.0, from, count, sampleRate);

        std::printf ("      Thres 50 %%, Sinus 1 kHz @ -6 dBFS:\n");
        std::printf ("      Typ A  THD %6.2f %%   h2 %.2e  h3 %.2e\n", thdA, h2A, h3A);
        std::printf ("      Typ B  THD %6.2f %%   h2 %.2e  h3 %.2e\n", thdB, h2B, h3B);

        check (thdA > 0.5, "Typ A verzerrt hoerbar", thdA, "%", 0.5);
        check (thdB > 0.5, "Typ B verzerrt hoerbar", thdB, "%", 0.5);

        // Beide Kurven aus SPEC §4 sind exakt ungerade und koennen daher gar
        // keine geraden Harmonischen erzeugen. Was hier steht, ist
        // Rechengenauigkeit. Die Prosa in §4 sagt etwas anderes - siehe
        // Annahme 6 und den Vermerk dort.
        check (h2A < h3A * 1.0e-6, "Typ A ohne gerade Harmonische", h2A, "", h3A * 1.0e-6);
        check (h2B < h3B * 1.0e-6, "Typ B ohne gerade Harmonische", h2B, "", h3B * 1.0e-6);
        check (std::abs (thdA - thdB) > 1.0, "A und B sind unterscheidbar",
               std::abs (thdA - thdB), "%", 1.0);
        check (isFinite (runA.output) && isFinite (runB.output),
               "Keine NaN oder Inf", 0.0, "", 0.0);

        // Kleinsignal-Steigung: A hebt um k/tanh(k) an, B laeuft mit Unity.
        // Das ist ein Pegelunterschied von gut 7 dB zwischen den beiden Typen.
        {
            const auto tiny  = makeSine (0.001f, 1000.0);
            const auto quietA = runEngine (tiny, fdParams (0.5f, 1.0f, 1.0f, 0));
            const auto quietB = runEngine (tiny, fdParams (0.5f, 1.0f, 1.0f, 1));

            const auto gainA = toneAmplitude (quietA.output, 0, 1000.0, from, count, sampleRate) / 0.001;
            const auto gainB = toneAmplitude (quietB.output, 0, 1000.0, from, count, sampleRate) / 0.001;
            const auto wantA = (double) (k / std::tanh (k));

            std::printf ("      Kleinsignal: A x%.3f (%+.1f dB), B x%.3f (%+.1f dB)\n",
                         gainA, 20.0 * std::log10 (gainA), gainB, 20.0 * std::log10 (gainB));

            check (std::abs (gainA - wantA) < 0.02, "Typ A Kleinsignal = k/tanh(k)", gainA, "", wantA);
            check (std::abs (gainB - 1.0) < 0.02,   "Typ B Kleinsignal = Unity",     gainB, "", 1.0);
        }

        // Ausgang bleibt in der von der Kurve vorgegebenen Schranke
        const auto  boundA = (double) (T / std::tanh (k)) * 1.02;
        const auto  peakA  = maxAbs (runA.output, runA.latency + 2048);
        check (peakA <= boundA, "Typ A bleibt unter T/tanh(k)", peakA, "", boundA);

        // Mix 0 % liefert exakt Dry * Post
        {
            const auto p      = fdParams (0.9f, 0.0f, 0.5f, 1);
            const auto run    = runEngine (input, p);
            const auto postDb = 0.5f;

            juce::AudioBuffer<float> reference (numChannels, numFrames);

            for (int ch = 0; ch < numChannels; ++ch)
                for (int n = 0; n < numFrames; ++n)
                    reference.setSample (ch, n, input.getSample (ch, n) * postDb);

            const auto err = maxAlignedError (run.output, reference, run.latency);
            check (err < 1.0e-6, "Mix 0 %% = Dry * Post", err, "", 1.0e-6);
        }

        // Typwechsel A -> B knackt nicht
        {
            DistortionEngine engine;
            engine.prepare (sampleRate, blockSize, numChannels);

            auto p = fdParams (0.7f, 1.0f, 1.0f, 0);
            engine.setParameters (p, true);

            juce::AudioBuffer<float> out;
            out.makeCopyOf (makeSine (0.8f, 220.0));

            juce::AudioBuffer<float> scratch (numChannels, blockSize);
            const int switchAt = 24576;

            for (int start = 0; start < numFrames; start += blockSize)
            {
                const int n = juce::jmin (blockSize, numFrames - start);

                if (start == switchAt)
                {
                    p.fdType = 1;
                    engine.setParameters (p, false);
                }

                juce::AudioBuffer<float> view (scratch.getArrayOfWritePointers(), numChannels, n);

                for (int ch = 0; ch < numChannels; ++ch)
                    view.copyFrom (ch, 0, out, ch, start, n);

                engine.process (view);

                for (int ch = 0; ch < numChannels; ++ch)
                    out.copyFrom (ch, start, view, ch, 0, n);
            }

            const auto stepQuiet  = juce::jmax (maxStep (out, 4096, switchAt - 1024),
                                                maxStep (out, switchAt + 8192, numFrames));
            const auto stepSwitch = maxStep (out, switchAt - 64, switchAt + 4096);

            check (stepSwitch <= stepQuiet * 1.5, "Typwechsel A -> B ohne Sprung",
                   stepSwitch, "", stepQuiet * 1.5);
        }
    }

    // -----------------------------------------------------------------------
    // (k) Modus 3 · Tube Amp
    // -----------------------------------------------------------------------
    {
        std::printf ("\n(k) Tube Amp\n");

        auto taParams = [] (float heat, float biasValue, float toneDb, int cls)
        {
            ModeParams p;
            p.mode      = (int) Mode::tubeAmp;
            p.preGainDb = 0.0f;
            p.taHeat    = heat;
            p.taBias    = biasValue;
            p.taToneDb  = toneDb;
            p.taClass   = cls;
            return p;
        };

        const auto input = makeSine (0.5f, 1000.0);
        const int  from  = 24000;              // eingeschwungen, Huellkurve steht
        const int  count = 48 * 200;

        const auto runA  = runEngine (input, taParams (0.8f, 0.5f, 0.0f, 0));
        const auto runAB = runEngine (input, taParams (0.8f, 0.5f, 0.0f, 1));

        const auto h2A  = toneAmplitude (runA.output,  0, 2000.0, from, count, sampleRate);
        const auto h3A  = toneAmplitude (runA.output,  0, 3000.0, from, count, sampleRate);
        const auto h2AB = toneAmplitude (runAB.output, 0, 2000.0, from, count, sampleRate);
        const auto h3AB = toneAmplitude (runAB.output, 0, 3000.0, from, count, sampleRate);

        std::printf ("      Heat 80 %%, Bias 50 %%, Sinus 1 kHz @ -6 dBFS:\n");
        std::printf ("      Class A   h2 %.3e  h3 %.3e   THD %.2f %%\n", h2A, h3A,
                     thdPercent (runA.output, 0, 1000.0, from, count, sampleRate));
        std::printf ("      Class AB  h2 %.3e  h3 %.3e   THD %.2f %%\n", h2AB, h3AB,
                     thdPercent (runAB.output, 0, 1000.0, from, count, sampleRate));

        // Der Kern des Modus: Class A ist asymmetrisch und erzeugt die
        // 2. Harmonische, Class AB ist als Gegentakt exakt ungerade.
        check (h2A > h3A * 0.05, "Class A bringt 2. Harmonische", h2A, "", h3A * 0.05);
        check (h2AB < h2A * 1.0e-3, "Class AB unterdrueckt sie um >60 dB", h2AB, "", h2A * 1.0e-3);

        // Warum nicht exakt null? Der Gegentakt g(x) = 0.5*(f(x+c) - f(-x+c)) ist
        // fuer festes c exakt ungerade. c haengt aber ueber die Huellkurve von |x|
        // ab, und |sin| traegt eine Komponente bei 2f. Die Huellkurve glaettet sie
        // stark, aber nicht restlos - dieser Rest moduliert den Arbeitspunkt und
        // erzeugt die verbleibende 2. Harmonische. Ohne Heat faellt die
        // Abhaengigkeit weg und der Gegentakt loescht exakt aus.
        {
            const auto runCold = runEngine (input, taParams (0.0f, 0.5f, 0.0f, 1));
            const auto h1Cold  = toneAmplitude (runCold.output, 0, 1000.0, from, count, sampleRate);
            const auto h2Cold  = toneAmplitude (runCold.output, 0, 2000.0, from, count, sampleRate);

            // Bezug ist die Grundwelle, nicht eine andere Harmonische: f(x+c) und
            // f(-x+c) werden an zwei unabhaengigen Stellen ausgewertet, ihre
            // Rundungsfehler heben sich nicht auf. Uebrig bleibt float-Aufloesung,
            // also rund 1.2e-7 bezogen auf den Pegel.
            std::printf ("      Class AB bei Heat 0 %%: h2 %.3e  (%.1f dB unter Grundwelle)\n",
                         h2Cold, 20.0 * std::log10 (h2Cold / h1Cold));
            check (h2Cold < h1Cold * 1.0e-6, "Class AB ohne Heat: ungerade bis float-Grenze",
                   h2Cold, "", h1Cold * 1.0e-6);
        }
        check (isFinite (runA.output) && isFinite (runAB.output), "Keine NaN oder Inf", 0.0, "", 0.0);

        // Der DC-Blocker haelt den Ausgang mittelwertfrei, obwohl der Shaper
        // asymmetrisch arbeitet.
        const auto dcA = std::abs (mean (runA.output, 0, from, count));
        check (dcA < 1.0e-4, "Kein Gleichanteil am Ausgang", dcA, "", 1.0e-4);

        // Auto-Gain: der Kleinsignalpegel darf sich mit Heat und Bias nicht bewegen.
        {
            const auto tiny = makeSine (0.001f, 1000.0);
            double worst = 0.0;

            for (float h : { 0.0f, 0.5f, 1.0f })
                for (float b : { 0.25f, 0.5f, 0.75f })
                    for (int cls : { 0, 1 })
                    {
                        const auto run  = runEngine (tiny, taParams (h, b, 0.0f, cls));
                        const auto gain = toneAmplitude (run.output, 0, 1000.0, from, count, sampleRate) / 0.001;
                        worst = juce::jmax (worst, std::abs (gain - 1.0));
                    }

            std::printf ("      Auto-Gain ueber 18 Kombinationen: groesste Abweichung %.3f dB\n",
                         20.0 * std::log10 (1.0 + worst));
            check (worst < 0.05, "Kleinsignalpegel bleibt bei Unity", worst, "", 0.05);
        }

        // Sag: unter Dauerlast sackt die Versorgung ein, der Pegel geht zurueck.
        {
            const auto loud = makeSine (0.9f, 220.0);
            const auto run  = runEngine (loud, taParams (1.0f, 0.5f, 0.0f, 0));

            const auto early = rms (run.output, 0, 200,   2048);    // ~4 ms, Huellkurve noch tief
            const auto late  = rms (run.output, 0, 33000, 2048);    // ~690 ms, Sag greift

            std::printf ("      Sag bei Heat 100 %%: %.4f -> %.4f  (%.2f dB)\n",
                         early, late, 20.0 * std::log10 (late / early));

            check (late < early * 0.9, "Pegel sackt unter Dauerlast", late, "", early * 0.9);
        }

        // Tone: High-Shelf +g/2, positives Tone macht also heller (SPEC §4,
        // korrigiert am 08.09.2026).
        {
            const auto runBright = runEngine (input, taParams (0.3f, 0.5f,  6.0f, 0));
            const auto runWarm   = runEngine (input, taParams (0.3f, 0.5f, -6.0f, 0));

            const auto highBright = toneAmplitude (runBright.output, 0, 5000.0, from, count, sampleRate);
            const auto highWarm   = toneAmplitude (runWarm.output,   0, 5000.0, from, count, sampleRate);

            std::printf ("      Tone: 5. Harmonische bei +6 dB %.3e, bei -6 dB %.3e\n",
                         highBright, highWarm);
            check (highBright > highWarm, "Tone +6 dB ist heller als -6 dB", highBright, "", highWarm);
        }

        // Klassenwechsel A -> AB knackt nicht
        {
            DistortionEngine engine;
            engine.prepare (sampleRate, blockSize, numChannels);

            auto p = taParams (0.7f, 0.5f, 0.0f, 0);
            engine.setParameters (p, true);

            juce::AudioBuffer<float> out;
            out.makeCopyOf (makeSine (0.7f, 220.0));

            juce::AudioBuffer<float> scratch (numChannels, blockSize);
            const int switchAt = 24576;

            for (int start = 0; start < numFrames; start += blockSize)
            {
                const int n = juce::jmin (blockSize, numFrames - start);

                if (start == switchAt)
                {
                    p.taClass = 1;
                    engine.setParameters (p, false);
                }

                juce::AudioBuffer<float> view (scratch.getArrayOfWritePointers(), numChannels, n);

                for (int ch = 0; ch < numChannels; ++ch)
                    view.copyFrom (ch, 0, out, ch, start, n);

                engine.process (view);

                for (int ch = 0; ch < numChannels; ++ch)
                    out.copyFrom (ch, start, view, ch, 0, n);
            }

            const auto stepQuiet  = juce::jmax (maxStep (out, 8192, switchAt - 1024),
                                                maxStep (out, switchAt + 8192, numFrames));
            const auto stepSwitch = maxStep (out, switchAt - 64, switchAt + 4096);

            check (stepSwitch <= stepQuiet * 1.5, "Klassenwechsel A -> AB ohne Sprung",
                   stepSwitch, "", stepQuiet * 1.5);
        }
    }

    // -----------------------------------------------------------------------
    // (l) Modus 4 · Deep Heat
    // -----------------------------------------------------------------------
    {
        std::printf ("\n(l) Deep Heat\n");

        auto tcParams = [] (float detail, float lowCut, float sub, int curve)
        {
            ModeParams p;
            p.mode       = (int) Mode::thermalClip;
            p.preGainDb  = 0.0f;
            p.tcDetail   = detail;
            p.tcLowCutHz = lowCut;
            p.tcSub      = sub;
            p.tcCurve    = curve;
            return p;
        };

        const int from  = 24000;
        const int count = 48 * 200;

        // Presetwerte aus SPEC §3
        const auto input   = makeSine (0.7f, 1000.0);
        const auto runHard = runEngine (input, tcParams (0.21f, 317.0f, 0.5f, 0));
        const auto runSoft = runEngine (input, tcParams (0.21f, 317.0f, 0.5f, 1));

        std::printf ("      Preset-Defaults, Sinus 1 kHz @ -3 dBFS:\n");
        std::printf ("      Hard  THD %.2f %%   Peak %.4f\n",
                     thdPercent (runHard.output, 0, 1000.0, from, count, sampleRate),
                     maxAbs (runHard.output, from));
        std::printf ("      Soft  THD %.2f %%   Peak %.4f\n",
                     thdPercent (runSoft.output, 0, 1000.0, from, count, sampleRate),
                     maxAbs (runSoft.output, from));

        check (isFinite (runHard.output) && isFinite (runSoft.output),
               "Keine NaN oder Inf", 0.0, "", 0.0);

        // Die Ausgangsstufe endet auf clamp(+-1) - das muss halten, egal wie
        // heiss es davor zugeht.
        {
            const auto hot = runEngine (makeSine (1.0f, 220.0),
                                        tcParams (1.0f, 20.0f, 1.0f, 0));
            const auto peak = maxAbs (hot.output, hot.latency + 2048);
            check (peak <= 1.0, "Ausgang bleibt in +-1", peak, "", 1.0);
            check (isFinite (hot.output), "Auch heiss keine NaN", 0.0, "", 0.0);
        }

        // Detail dosiert das zurueckgefuehrte Residuum: mehr Detail, anderes
        // Spektrum. Bei Detail 0 ist k = 0 und der Pfad stumm.
        {
            // Der Delta-Pfad lebt von dem, was der Clipper abschneidet. Bleibt
            // das Signal unter +-1, ist d = 0 und Detail wirkt ueberhaupt nicht.
            // Deshalb hier mit Pre-Gain, sonst prueft der Test nichts.
            auto driven = [&] (float det)
            {
                auto p = tcParams (det, 317.0f, 0.5f, 0);
                p.preGainDb = 12.0f;
                return runEngine (input, p);
            };

            const auto flat = driven (0.0f);
            const auto rich = driven (1.0f);

            const auto h3Flat = toneAmplitude (flat.output, 0, 3000.0, from, count, sampleRate);
            const auto h3Rich = toneAmplitude (rich.output, 0, 3000.0, from, count, sampleRate);

            std::printf ("      Mit +12 dB Pre-Gain: Detail 0 %% -> h3 %.3e,  100 %% -> h3 %.3e\n",
                         h3Flat, h3Rich);
            check (std::abs (h3Rich - h3Flat) > h3Flat * 0.01,
                   "Detail veraendert das Spektrum", std::abs (h3Rich - h3Flat), "", h3Flat * 0.01);

            // Und der Gegenbeweis: ohne Pegel ist der Pfad stumm.
            const auto quietFlat = runEngine (makeSine (0.3f, 1000.0), tcParams (0.0f, 317.0f, 0.0f, 0));
            const auto quietRich = runEngine (makeSine (0.3f, 1000.0), tcParams (1.0f, 317.0f, 0.0f, 0));
            const auto quietDiff = maxAlignedError (quietRich.output, quietFlat.output, 0);

            std::printf ("      Ohne Uebersteuerung (Sub 0 %%): Unterschied %.3e\n", quietDiff);
            check (quietDiff == 0.0, "Unter +-1 ist der Delta-Pfad stumm", quietDiff, "", 0.0);
        }

        // Sub geht VOR den Clipper und hebt den Bass an.
        {
            const auto bass    = makeSine (0.3f, 60.0);
            const auto noSub   = runEngine (bass, tcParams (0.21f, 317.0f, 0.0f, 0));
            const auto withSub = runEngine (bass, tcParams (0.21f, 317.0f, 1.0f, 0));

            const auto lowNo   = toneAmplitude (noSub.output,   0, 60.0, from, 48 * 400, sampleRate);
            const auto lowWith = toneAmplitude (withSub.output, 0, 60.0, from, 48 * 400, sampleRate);

            std::printf ("      Sub 0 %% -> 60 Hz %.4f,  Sub 100 %% -> 60 Hz %.4f\n", lowNo, lowWith);
            check (lowWith > lowNo, "Sub hebt 60 Hz an", lowWith, "", lowNo);
        }

        // Der Tone-Shelf folgt SPEC §4: Sub 50 % ergibt genau -9 dB.
        {
            const auto toneNorm = (-(0.5f) * 4.0f) / 8.0f + 0.5f;
            const auto toneDb   = (double) fl::flGainToDb (toneNorm);
            check (std::abs (toneDb + 9.0) < 1.0e-4, "Tone-Shelf bei Sub 50 % = -9 dB",
                   toneDb, "dB", -9.0);
        }

        // Kurvenwechsel Hard -> Soft knackt nicht
        {
            DistortionEngine engine;
            engine.prepare (sampleRate, blockSize, numChannels);

            auto p = tcParams (0.5f, 317.0f, 0.5f, 0);
            engine.setParameters (p, true);

            juce::AudioBuffer<float> out;
            out.makeCopyOf (makeSine (0.8f, 220.0));

            juce::AudioBuffer<float> scratch (numChannels, blockSize);
            const int switchAt = 24576;

            for (int start = 0; start < numFrames; start += blockSize)
            {
                const int n = juce::jmin (blockSize, numFrames - start);

                if (start == switchAt)
                {
                    p.tcCurve = 1;
                    engine.setParameters (p, false);
                }

                juce::AudioBuffer<float> view (scratch.getArrayOfWritePointers(), numChannels, n);

                for (int ch = 0; ch < numChannels; ++ch)
                    view.copyFrom (ch, 0, out, ch, start, n);

                engine.process (view);

                for (int ch = 0; ch < numChannels; ++ch)
                    out.copyFrom (ch, start, view, ch, 0, n);
            }

            const auto stepQuiet  = juce::jmax (maxStep (out, 8192, switchAt - 1024),
                                                maxStep (out, switchAt + 8192, numFrames));
            const auto stepSwitch = maxStep (out, switchAt - 64, switchAt + 4096);

            check (stepSwitch <= stepQuiet * 1.5, "Kurvenwechsel Hard -> Soft ohne Sprung",
                   stepSwitch, "", stepQuiet * 1.5);
        }
    }

    // -----------------------------------------------------------------------
    // (m) Modus 5 · Blackout
    // -----------------------------------------------------------------------
    {
        std::printf ("\n(m) Blackout\n");

        auto boParams = [] (float detail, float lowCut, float crush, int curve)
        {
            ModeParams p;
            p.mode       = (int) Mode::blackout;
            p.preGainDb  = 0.0f;
            p.boDetail   = detail;
            p.boLowCutHz = lowCut;
            p.boCrush    = crush;
            p.boCurve    = curve;
            return p;
        };

        const int from  = 24000;
        const int count = 48 * 200;

        const auto input   = makeSine (0.7f, 1000.0);
        const auto runHard = runEngine (input, boParams (0.347f, 317.0f, 1.0f, 0));
        const auto runSoft = runEngine (input, boParams (0.347f, 317.0f, 1.0f, 1));

        std::printf ("      Preset-Defaults, Sinus 1 kHz @ -3 dBFS:\n");
        std::printf ("      Hard  THD %.2f %%   Peak %.4f\n",
                     thdPercent (runHard.output, 0, 1000.0, from, count, sampleRate),
                     maxAbs (runHard.output, from));
        std::printf ("      Soft  THD %.2f %%   Peak %.4f\n",
                     thdPercent (runSoft.output, 0, 1000.0, from, count, sampleRate),
                     maxAbs (runSoft.output, from));

        check (isFinite (runHard.output) && isFinite (runSoft.output),
               "Keine NaN oder Inf", 0.0, "", 0.0);

        // Die beiden Halbwellen-Ketten begrenzen bei -1 und +1, die Summe also
        // ebenfalls. Auch mit voller Detail-Rueckfuehrung.
        {
            const auto hot  = runEngine (makeSine (1.0f, 220.0), boParams (1.0f, 20.0f, 0.0f, 0));
            const auto peak = maxAbs (hot.output, hot.latency + 4096);
            check (peak <= 1.001, "Ausgang bleibt in +-1", peak, "", 1.001);
            check (isFinite (hot.output), "Auch heiss keine NaN", 0.0, "", 0.0);
        }

        // Kein DC-Blocker im Modus - der Gleichanteil der beiden Halbwellen muss
        // sich in der Summe von selbst aufheben. Genau das wird hier geprueft.
        {
            const auto dc = std::abs (mean (runHard.output, 0, from, count));
            std::printf ("      Gleichanteil der Summe a + b: %.3e\n", dc);
            check (dc < 5.0e-3, "Halbwellen heben sich in der Summe auf", dc, "", 5.0e-3);
        }

        // Weniger Crush = dunkler UND lauter (SPEC §4).
        {
            const auto bright = runEngine (input, boParams (0.347f, 317.0f, 1.0f, 0));
            const auto dark   = runEngine (input, boParams (0.347f, 317.0f, 0.0f, 0));

            const auto rmsBright = rms (bright.output, 0, from, count);
            const auto rmsDark   = rms (dark.output,   0, from, count);

            std::printf ("      Crush 100 %%: RMS %.4f\n", rmsBright);
            std::printf ("      Crush   0 %%: RMS %.4f\n", rmsDark);
            check (rmsDark > rmsBright, "Weniger Crush ist lauter", rmsDark, "", rmsBright);

            // Die drei EQ-Werte aus SPEC §4 direkt nachrechnen.
            check (std::abs ((double) fl::flGainToDb (0.0f * 0.5f) + 18.0) < 1.0e-3,
                   "Crush 0 %: High-Shelf -18 dB", (double) fl::flGainToDb (0.0f), "dB", -18.0);
            check (std::abs ((double) fl::flGainToDb (0.165f) + 12.06) < 0.02,
                   "Crush 0 %: Low-Shelf -12 dB", (double) fl::flGainToDb (0.165f), "dB", -12.06);
            check (std::abs ((double) fl::flGainToDb (0.83f) - 11.88) < 0.02,
                   "Crush 0 %: Level +11.9 dB", (double) fl::flGainToDb (0.83f), "dB", 11.88);

            // "Dunkler" gilt fuer den EQ. Im Ergebnis ueberdeckt das laute
            // Signal das aber, weil der Pegelanstieg die beiden
            // Halbwellen-Begrenzer treibt und dabei Obertoene erzeugt - genau
            // der Charakter, den SPEC §4 beschreibt. Um den EQ allein zu sehen,
            // muss der Pegel so klein sein, dass nichts begrenzt.
            const auto quiet1k = makeSine (0.02f, 1000.0);
            const auto quiet5k = makeSine (0.02f, 5000.0);

            auto balance = [&] (float crush)
            {
                const auto low  = runEngine (quiet1k, boParams (0.347f, 317.0f, crush, 0));
                const auto high = runEngine (quiet5k, boParams (0.347f, 317.0f, crush, 0));

                return toneAmplitude (high.output, 0, 5000.0, from, count, sampleRate)
                     / toneAmplitude (low.output,  0, 1000.0, from, count, sampleRate);
            };

            const auto balBright = balance (1.0f);
            const auto balDark   = balance (0.0f);

            std::printf ("      Ohne Begrenzung, 5 kHz / 1 kHz: Crush 100 %% = %.3f, Crush 0 %% = %.3f\n",
                         balBright, balDark);
            check (balDark < balBright, "Weniger Crush faerbt dunkler", balDark, "", balBright);
        }

        // Detail dosiert die Ueberkreuz-Injektion.
        {
            // Auch hier: ohne Uebersteuerung ist d = 0 und Detail ohne Wirkung.
            auto driven = [&] (float det)
            {
                auto p = boParams (det, 317.0f, 1.0f, 0);
                p.preGainDb = 12.0f;
                return runEngine (input, p);
            };

            const auto flat = driven (0.0f);
            const auto rich = driven (1.0f);

            const auto h3Flat = toneAmplitude (flat.output, 0, 3000.0, from, count, sampleRate);
            const auto h3Rich = toneAmplitude (rich.output, 0, 3000.0, from, count, sampleRate);

            std::printf ("      Mit +12 dB Pre-Gain: Detail 0 %% -> h3 %.3e,  100 %% -> h3 %.3e\n",
                         h3Flat, h3Rich);
            check (std::abs (h3Rich - h3Flat) > h3Flat * 0.01,
                   "Detail veraendert das Spektrum", std::abs (h3Rich - h3Flat), "", h3Flat * 0.01);
        }

        // Kurvenwechsel Hard -> Soft knackt nicht
        {
            DistortionEngine engine;
            engine.prepare (sampleRate, blockSize, numChannels);

            auto p = boParams (0.5f, 317.0f, 1.0f, 0);
            engine.setParameters (p, true);

            juce::AudioBuffer<float> out;
            out.makeCopyOf (makeSine (0.8f, 220.0));

            juce::AudioBuffer<float> scratch (numChannels, blockSize);
            const int switchAt = 24576;

            for (int start = 0; start < numFrames; start += blockSize)
            {
                const int n = juce::jmin (blockSize, numFrames - start);

                if (start == switchAt)
                {
                    p.boCurve = 1;
                    engine.setParameters (p, false);
                }

                juce::AudioBuffer<float> view (scratch.getArrayOfWritePointers(), numChannels, n);

                for (int ch = 0; ch < numChannels; ++ch)
                    view.copyFrom (ch, 0, out, ch, start, n);

                engine.process (view);

                for (int ch = 0; ch < numChannels; ++ch)
                    out.copyFrom (ch, start, view, ch, 0, n);
            }

            const auto stepQuiet  = juce::jmax (maxStep (out, 8192, switchAt - 1024),
                                                maxStep (out, switchAt + 8192, numFrames));
            const auto stepSwitch = maxStep (out, switchAt - 64, switchAt + 4096);

            check (stepSwitch <= stepQuiet * 1.5, "Kurvenwechsel Hard -> Soft ohne Sprung",
                   stepSwitch, "", stepQuiet * 1.5);
        }

        // Rundgang durch alle Modi: nichts knackt, Latenz bleibt stehen.
        {
            DistortionEngine engine;
            engine.prepare (sampleRate, blockSize, numChannels);

            ModeParams p;
            p.preGainDb = 6.0f;
            engine.setParameters (p, true);

            const int latency = engine.getLatencySamples();

            juce::AudioBuffer<float> out;
            out.makeCopyOf (makeSine (0.6f, 220.0));

            juce::AudioBuffer<float> scratch (numChannels, blockSize);
            const int step = 7680;                       // 15 Bloecke, 6 Modi passen in 1 s
            bool latencyHeld = true;

            for (int start = 0; start < numFrames; start += blockSize)
            {
                const int n = juce::jmin (blockSize, numFrames - start);

                if (start % step == 0 && start > 0)
                {
                    p.mode = juce::jmin (numModes - 1, start / step);
                    engine.setParameters (p, false);
                }

                juce::AudioBuffer<float> view (scratch.getArrayOfWritePointers(), numChannels, n);

                for (int ch = 0; ch < numChannels; ++ch)
                    view.copyFrom (ch, 0, out, ch, start, n);

                engine.process (view);
                latencyHeld = latencyHeld && engine.getLatencySamples() == latency;

                for (int ch = 0; ch < numChannels; ++ch)
                    out.copyFrom (ch, start, view, ch, 0, n);
            }

            std::printf ("      Rundgang durch alle %d Modi bei Latenz %d\n", numModes, latency);
            check (latencyHeld, "Latenz ueber alle Wechsel konstant", latencyHeld ? 0.0 : 1.0, "", 0.0);
            check (isFinite (out), "Rundgang ohne NaN", 0.0, "", 0.0);
        }
    }

    // -----------------------------------------------------------------------
    // (o) Modus 6 · Wavefold
    // -----------------------------------------------------------------------
    {
        std::printf ("\n(o) Wavefold\n");

        auto wfParams = [] (float preDb, float fold, float squash, float kick, int shape)
        {
            ModeParams p;
            p.mode = (int) Mode::wavefold;
            p.preGainDb = preDb;
            p.wfFold = fold;  p.wfSquash = squash;  p.wfKick = kick;  p.wfShape = shape;
            return p;
        };

        const int from = 16384, count = 24000;          // eingeschwungen, ganze Perioden

        // Kennlinien
        {
            double identity = 0.0;
            for (float u = -1.0f; u <= 1.0f; u += 0.01f)
                identity = juce::jmax (identity, (double) std::abs (WavefoldMode::foldTriangle (u) - u));

            check (identity < 1.0e-5, "Tri: bis zur Kante unveraendert", identity, "", 1.0e-5);

            const double turned = WavefoldMode::foldTriangle (1.5f);
            check (std::abs (turned - 0.5) < 1.0e-5, "Tri: 1.5 klappt auf 0.5 zurueck", turned, "", 0.5);

            const double through = WavefoldMode::foldTriangle (3.0f);
            check (std::abs (through + 1.0) < 1.0e-5, "Tri: 3.0 landet auf der Gegenkante", through, "", -1.0);
        }

        // Fold bringt Obertoene, Tri mehr als Sine in der Hoehe
        {
            const auto in = makeSine (0.5f, 1000.0);
            const auto dry  = runEngine (in, wfParams (0.0f, 0.0f, 0.0f, 0.0f, 1));
            const auto sine = runEngine (in, wfParams (12.0f, 0.5f, 0.0f, 0.0f, 0));
            const auto tri  = runEngine (in, wfParams (12.0f, 0.5f, 0.0f, 0.0f, 1));

            const auto thdDry  = thdPercent (dry.output,  0, 1000.0, from, count, sampleRate);
            const auto thdSine = thdPercent (sine.output, 0, 1000.0, from, count, sampleRate);
            const auto thdTri  = thdPercent (tri.output,  0, 1000.0, from, count, sampleRate);
            const auto h2      = toneAmplitude (tri.output, 0, 2000.0, from, count, sampleRate);

            std::printf ("      1 kHz @ -6 dBFS: Fold 0 %% THD %.3f %%,  +12 dB / Fold 50 %%: Sine %.0f %%, Tri %.0f %%\n",
                         thdDry, thdSine, thdTri);
            check (thdDry < 0.1, "Fold 0 % und Pre-Gain 0 verzerren nicht", thdDry, "%", 0.1);
            check (juce::jmin (thdSine, thdTri) > 50.0, "Fold 50 % faltet deutlich", juce::jmin (thdSine, thdTri), "%", 50.0);
            const auto h2Dry = toneAmplitude (dry.output, 0, 2000.0, from, count, sampleRate);
            check (h2Dry < 1.0e-3, "Fold 0 % ist symmetrisch", h2Dry, "", 1.0e-3);
            check (h2 > 1.0e-2, "Fold 50 % faltet schief (2. Harmonische)", h2, "", 1.0e-2);
        }

        // Kick: laeuft an Pre-Gain und Faltung vorbei
        {
            const auto in = makeSine (0.25f, 50.0);
            const auto kept   = runEngine (in, wfParams (18.0f, 0.0f, 0.6f, 1.0f, 0));
            const auto blown  = runEngine (in, wfParams (18.0f, 1.0f, 0.6f, 1.0f, 0));
            const auto folded = runEngine (in, wfParams (18.0f, 0.6f, 0.6f, 0.0f, 0));

            const auto levelDb = 20.0 * std::log10 (toneAmplitude (kept.output, 0, 50.0, from, count, sampleRate) / 0.25);
            const auto thdKept   = thdPercent (kept.output,   0, 50.0, from, count, sampleRate);
            const auto thdBlown  = thdPercent (blown.output,  0, 50.0, from, count, sampleRate);
            const auto thdFolded = thdPercent (folded.output, 0, 50.0, from, count, sampleRate);

            std::printf ("      50 Hz bei +18 dB Pre-Gain: Kick 100 %% -> %+.2f dB, THD %.2f %%;  Kick 0 %% -> THD %.0f %%\n",
                         levelDb, thdKept, thdFolded);
            check (levelDb > 4.0 && levelDb < 6.5, "Kick 100 %: Pegel nur um den Boost hoeher", levelDb, "dB", 6.5);
            check (thdFolded > 50.0, "Kick 0 %: der Bass faltet mit", thdFolded, "%", 50.0);
            check (thdKept < 1.0, "Kick 100 %, Fold 0 %: der Bass bleibt sauber", thdKept, "%", 1.0);
            check (thdBlown > 10.0 && thdBlown < 60.0, "Kick 100 %, Fold 100 %: gesaettigt, nicht gefaltet", thdBlown, "%", 60.0);

            const auto kept50 = toneAmplitude (blown.output, 0, 50.0, from, count, sampleRate);
            check (kept50 > 0.25, "Die Grundwelle der Kick bleibt erhalten", kept50, "", 0.25);
        }

        // Squash: ein leiser und ein lauter Schlag kommen auf denselben Pegel
        {
            juce::AudioBuffer<float> hits (numChannels, numFrames);
            hits.clear();

            auto hit = [&hits] (int start, float amplitude)
            {
                for (int n = 0; n < 9600; ++n)
                    for (int ch = 0; ch < numChannels; ++ch)
                        hits.setSample (ch, start + n, amplitude * std::exp (-(float) n / 4000.0f)
                            * (float) std::sin (2.0 * juce::MathConstants<double>::pi * 400.0 * n / sampleRate));
            };
            hit (2400, 0.05f);
            hit (26400, 0.8f);

            auto spreadDb = [&] (float squash)
            {
                const auto run = runEngine (hits, wfParams (0.0f, 0.0f, squash, 0.0f, 1));
                return 20.0 * std::log10 (rms (run.output, 0, 26400 + run.latency, 7200)
                                        / rms (run.output, 0,  2400 + run.latency, 7200));
            };

            const auto open = spreadDb (0.0f), squashed = spreadDb (1.0f);
            std::printf ("      Zwei Schlaege mit 24 dB Abstand: Squash 0 %% -> %.1f dB, 100 %% -> %.1f dB\n", open, squashed);
            check (std::abs (open - 24.1) < 0.5, "Squash 0 % laesst die Dynamik stehen", open, "dB", 24.1);
            check (std::abs (squashed) < 6.0, "Squash 100 %: Schlaege fast gleich laut", squashed, "dB", 6.0);
        }

        // Extremwerte: endlich, unter Vollaussteuerung, Stille bleibt Stille
        {
            const auto hot = runEngine (makeSine (1.0f, 97.0), wfParams (30.0f, 1.0f, 1.0f, 1.0f, 1));
            const auto peak = maxAbs (hot.output, 0);
            check (isFinite (hot.output), "Alles auf Anschlag ohne NaN", 0.0, "", 0.0);
            check (peak <= 1.0, "Alles auf Anschlag bleibt unter 0 dBFS", peak, "", 1.0);

            juce::AudioBuffer<float> silence (numChannels, numFrames);
            silence.clear();
            const auto quiet = maxAbs (runEngine (silence, wfParams (30.0f, 1.0f, 1.0f, 1.0f, 0)).output, 0);
            check (quiet < 1.0e-9, "Stille bleibt Stille", quiet, "", 1.0e-9);
        }

        // Formwechsel blendet. Kleinsignal, damit der Sprung nicht in den Kanten untergeht
        {
            DistortionEngine engine;
            engine.prepare (sampleRate, blockSize, numChannels);
            auto p = wfParams (0.0f, 0.25f, 0.5f, 0.0f, 0);
            engine.setParameters (p, true);

            auto out = makeSine (0.8f, 220.0);
            const int switchAt = 24576;

            for (int start = 0; start < numFrames; start += blockSize)
            {
                const int n = juce::jmin (blockSize, numFrames - start);

                if (start == switchAt)
                {
                    p.wfShape = 1;
                    engine.setParameters (p, false);
                }

                float* view[] = { out.getWritePointer (0, start), out.getWritePointer (1, start) };
                juce::AudioBuffer<float> part (view, numChannels, n);
                engine.process (part);
            }

            const auto stepQuiet  = juce::jmax (maxStep (out, 8192, switchAt - 1024),
                                                maxStep (out, switchAt + 8192, numFrames));
            const auto stepSwitch = maxStep (out, switchAt - 64, switchAt + 4096);
            check (stepSwitch <= stepQuiet * 1.5, "Formwechsel Sine -> Tri ohne Sprung",
                   stepSwitch, "", stepQuiet * 1.5);
        }
    }

    // -----------------------------------------------------------------------
    // (n) Werks-Presets
    // -----------------------------------------------------------------------
    {
        std::printf ("\n(n) Werks-Presets\n");

        // -12 dBFS Sinus, so wie es in der Abnahme steht
        const auto input = makeSine (juce::Decibels::decibelsToGain (-12.0f), 220.0);

        std::vector<juce::AudioBuffer<float>> rendered;
        double loudest = 0.0;
        const char* loudestName = "";

        for (int i = 0; i < presets::count; ++i)
        {
            const auto& preset = presets::all[i];

            ModeParams p;
            presets::fill (preset, p);

            auto run = runEngine (input, p);
            const auto peak = maxAbs (run.output, run.latency + 4096);
            const auto rms  = rms_ (run.output, 0, run.latency + 4096, 24000);

            if (peak > loudest)
            {
                loudest = peak;
                loudestName = preset.name;
            }

            std::printf ("      %-16s Modus %d   Peak %6.3f (%+6.2f dBFS)   RMS %+6.2f dBFS%s\n",
                         preset.name, preset.mode + 1, peak,
                         20.0 * std::log10 (juce::jmax (1.0e-9, peak)),
                         20.0 * std::log10 (juce::jmax (1.0e-9, rms)),
                         peak >= 1.0 ? "   voll ausgesteuert (Bauart)" : "");

            rendered.push_back (std::move (run.output));
        }

        /*  Ein Clipper, der Vollaussteuerung erreicht, ist nicht fehlerhaft -
            bei Modus 4 und 5 ist genau das die Bauart. Was hier abgesichert
            wird, ist ein versehentlich zu heisses Preset. Die 0.25 dB Toleranz
            decken das Ueberschwingen des Rekonstruktionsfilters beim
            Heruntertakten ab; mathematisch kann die Summe nicht ueber 1 gehen. */
        const auto ceiling = (double) juce::Decibels::decibelsToGain (0.25f);
        check (loudest <= ceiling, "Kein Preset uebersteuert versehentlich", loudest,
               loudestName, ceiling);

        // Und keines darf unbrauchbar leise sein
        double quietest = 1.0e9;
        const char* quietestName = "";

        for (int i = 0; i < presets::count; ++i)
        {
            ModeParams p;
            presets::fill (presets::all[i], p);

            const auto run = runEngine (input, p);
            const auto peak = maxAbs (run.output, run.latency + 4096);

            if (peak < quietest)
            {
                quietest = peak;
                quietestName = presets::all[i].name;
            }
        }

        const auto floorLevel = (double) juce::Decibels::decibelsToGain (-20.0f);
        check (quietest >= floorLevel, "Kein Preset ist unbrauchbar leise", quietest,
               quietestName, floorLevel);

        // Hoerbar verschieden: Presets desselben Modus duerfen sich nicht gleichen
        double closest = 1.0e9;
        const char* closestPair = "";

        for (int a = 0; a < presets::count; ++a)
            for (int b = a + 1; b < presets::count; ++b)
            {
                if (presets::all[a].mode != presets::all[b].mode)
                    continue;

                double worst = 0.0;

                for (int ch = 0; ch < numChannels; ++ch)
                    for (int n = 8192; n < 32768; ++n)
                        worst = juce::jmax (worst, (double) std::abs (rendered[(size_t) a].getSample (ch, n)
                                                                    - rendered[(size_t) b].getSample (ch, n)));

                if (worst < closest)
                {
                    closest = worst;
                    closestPair = presets::all[a].name;
                }
            }

        std::printf ("      Aehnlichstes Paar im selben Modus: %s, groesster Unterschied %.4f\n",
                     closestPair, closest);
        check (closest > 0.01, "Presets eines Modus sind unterscheidbar", closest, "", 0.01);
    }

    std::printf ("\n%d von %d Pruefungen bestanden.\n\n", checks - failures, checks);

    return failures == 0 ? 0 : 1;
}
