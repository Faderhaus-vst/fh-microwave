/*
    MicrowaveCompare — stellt die Modi der FL-Vorlage gegenueber (SPEC §6).

    Ablauf:
      1. Erzeugt tests/reference/input.wav, falls es fehlt.
      2. Sucht zu jedem nachgebauten Modus die FL-Referenz.
      3. Rendert dasselbe Signal durch den Modus und vergleicht Pegel,
         Terzband-Spektrum und Klirrfaktor bei 1 kHz.

    Ohne Referenzdateien laeuft das Programm sauber durch und sagt nur, welche
    fehlen - es ist dann kein Fehler, sondern der erwartete Zustand.
*/

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>

#include "DistortionEngine.h"

#include <cstdio>
#include <vector>

namespace
{
constexpr double sampleRate  = 48000.0;
constexpr int    numChannels = 2;
constexpr int    blockSize   = 512;

// Aufbau des Testsignals, in Samples
constexpr int toneStart  = 0;
constexpr int toneLength = 48000;                       // 1 s Sinus 1 kHz, fuer THD
constexpr int sweepStart = toneStart + toneLength;
constexpr int sweepLength = 48000 * 4;                  // 4 s Sweep 20 Hz .. 20 kHz
constexpr int drumsStart = sweepStart + sweepLength;
constexpr int drumsLength = 48000 * 3;                  // 3 s Perkussion
constexpr int totalLength = drumsStart + drumsLength;

constexpr double toneFrequency = 1000.0;
constexpr float  signalPeak    = 0.5f;                  // -6 dBFS

juce::File referenceDir()
{
    return juce::File (juce::String (MICROWAVE_REFERENCE_DIR));
}

// -------------------------------------------------------------------------
// Testsignal
// -------------------------------------------------------------------------
float lcg (juce::uint32& state)
{
    state = state * 1664525u + 1013904223u;
    return (float) ((double) (state >> 8) / (double) (1u << 24)) * 2.0f - 1.0f;
}

/** Synthetische Perkussion. Kein echter Drum-Loop - sie liefert nur die
    Transienten, an denen sich Clipper unterscheiden. */
void renderPercussion (juce::AudioBuffer<float>& buffer, int start, int length)
{
    juce::uint32 rng = 0xBEEF01u;

    struct Hit { int at; double freq; double decay; float level; bool noisy; };

    const Hit pattern[] =
    {
        {     0,  55.0, 0.18, 0.95f, false },   // Kick
        {  6000, 210.0, 0.10, 0.55f, true  },   // Snare
        { 12000,  55.0, 0.18, 0.90f, false },
        { 15000, 8000.0, 0.03, 0.30f, true },   // Hat
        { 18000, 210.0, 0.10, 0.60f, true  },
        { 24000,  55.0, 0.16, 0.85f, false },
    };

    const int patternLength = 24000;   // 0.5 s

    for (int n = 0; n < length; ++n)
    {
        const int inPattern = n % patternLength;
        float value = 0.0f;

        for (const auto& hit : pattern)
        {
            const int since = inPattern - hit.at % patternLength;

            if (since < 0 || since > 24000)
                continue;

            const double t   = (double) since / sampleRate;
            const double env = std::exp (-t / hit.decay);
            const auto   osc = hit.noisy ? lcg (rng)
                                         : (float) std::sin (2.0 * juce::MathConstants<double>::pi * hit.freq * t);

            value += hit.level * (float) env * osc;
        }

        for (int ch = 0; ch < numChannels; ++ch)
            buffer.setSample (ch, start + n, juce::jlimit (-1.0f, 1.0f, value * (ch == 0 ? 1.0f : 0.92f)));
    }
}

juce::AudioBuffer<float> makeTestSignal()
{
    juce::AudioBuffer<float> b (numChannels, totalLength);
    b.clear();

    for (int n = 0; n < toneLength; ++n)
    {
        const auto v = signalPeak * (float) std::sin (2.0 * juce::MathConstants<double>::pi
                                                      * toneFrequency * n / sampleRate);

        for (int ch = 0; ch < numChannels; ++ch)
            b.setSample (ch, toneStart + n, v);
    }

    // Logarithmischer Sweep - gleiche Energie pro Oktave
    {
        const double f0 = 20.0, f1 = 20000.0;
        const double dur = (double) sweepLength / sampleRate;
        const double kk = std::log (f1 / f0);

        for (int n = 0; n < sweepLength; ++n)
        {
            const double t = (double) n / sampleRate;
            const double phase = 2.0 * juce::MathConstants<double>::pi * f0 * dur / kk
                                 * (std::exp (kk * t / dur) - 1.0);
            const auto v = signalPeak * (float) std::sin (phase);

            for (int ch = 0; ch < numChannels; ++ch)
                b.setSample (ch, sweepStart + n, v);
        }
    }

    renderPercussion (b, drumsStart, drumsLength);
    return b;
}

// -------------------------------------------------------------------------
// WAV
// -------------------------------------------------------------------------
bool writeWav (const juce::File& file, const juce::AudioBuffer<float>& buffer)
{
    file.getParentDirectory().createDirectory();
    file.deleteFile();

    juce::WavAudioFormat format;
    std::unique_ptr<juce::OutputStream> stream = file.createOutputStream();

    if (stream == nullptr)
        return false;

    // Die neue API uebernimmt den Stream, deshalb per Referenz und ohne release().
    auto writer = format.createWriterFor (stream,
                                          juce::AudioFormatWriterOptions{}
                                              .withSampleRate (sampleRate)
                                              .withNumChannels (buffer.getNumChannels())
                                              .withBitsPerSample (24));

    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer (buffer, 0, buffer.getNumSamples());
}

bool readWav (const juce::File& file, juce::AudioBuffer<float>& buffer, double& rate)
{
    juce::AudioFormatManager manager;
    manager.registerBasicFormats();

    std::unique_ptr<juce::AudioFormatReader> reader (manager.createReaderFor (file));

    if (reader == nullptr)
        return false;

    rate = reader->sampleRate;
    buffer.setSize ((int) reader->numChannels, (int) reader->lengthInSamples);
    reader->read (&buffer, 0, (int) reader->lengthInSamples, 0, true, true);
    return true;
}

// -------------------------------------------------------------------------
// Messungen
// -------------------------------------------------------------------------
double rmsDb (const juce::AudioBuffer<float>& b, int channel, int from, int count)
{
    from  = juce::jlimit (0, juce::jmax (0, b.getNumSamples() - 1), from);
    count = juce::jmin (count, b.getNumSamples() - from);

    double sum = 0.0;

    for (int i = 0; i < count; ++i)
    {
        const auto x = (double) b.getSample (channel, from + i);
        sum += x * x;
    }

    return 20.0 * std::log10 (juce::jmax (1.0e-12, std::sqrt (sum / juce::jmax (1, count))));
}

double toneAmplitude (const juce::AudioBuffer<float>& b, int channel,
                      double freqHz, int from, int count)
{
    double re = 0.0, im = 0.0;

    for (int i = 0; i < count; ++i)
    {
        const auto x = (double) b.getSample (channel, from + i);
        const auto w = 2.0 * juce::MathConstants<double>::pi * freqHz * i / sampleRate;

        re += x * std::cos (w);
        im -= x * std::sin (w);
    }

    return 2.0 * std::sqrt (re * re + im * im) / count;
}

double thdPercent (const juce::AudioBuffer<float>& b, int channel, int from, int count)
{
    const auto h1 = toneAmplitude (b, channel, toneFrequency, from, count);

    if (h1 < 1.0e-9)
        return 0.0;

    double sum = 0.0;

    for (int h = 2; h <= 10; ++h)
    {
        const auto f = toneFrequency * h;

        if (f >= sampleRate * 0.5)
            break;

        const auto a = toneAmplitude (b, channel, f, from, count);
        sum += a * a;
    }

    return 100.0 * std::sqrt (sum) / h1;
}

/**
    Bester ganzzahliger Versatz per normierter Kreuzkorrelation - die
    FL-Renderings bringen ihre eigene Latenz mit.

    Ausgerichtet wird auf dem Perkussions-Abschnitt, nicht auf dem Sinus: ein
    1-kHz-Ton wiederholt sich alle 48 Samples, seine Korrelation hat also alle
    48 Samples ein gleich hohes Maximum und das Ergebnis ist reine Glueckssache.
    Transienten liefern eine eindeutige Spitze.

    Normiert wird auf die Energie im Referenzfenster, sonst gewinnt schlicht der
    Versatz mit dem lautesten Ausschnitt.
*/
int findOffset (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b,
                int from, int count, int searchRange)
{
    constexpr int stride = 3;

    double best = -1.0e30;
    int    bestOffset = 0;

    for (int off = -searchRange; off <= searchRange; ++off)
    {
        double dot = 0.0, energy = 0.0;

        for (int i = 0; i < count; i += stride)
        {
            const int ia = from + i;
            const int ib = from + i + off;

            if (ia < 0 || ia >= a.getNumSamples() || ib < 0 || ib >= b.getNumSamples())
                continue;

            const auto va = (double) a.getSample (0, ia);
            const auto vb = (double) b.getSample (0, ib);

            dot    += va * vb;
            energy += vb * vb;
        }

        const auto score = dot / std::sqrt (juce::jmax (1.0e-12, energy));

        if (score > best)
        {
            best = score;
            bestOffset = off;
        }
    }

    return bestOffset;
}

/** Terzband-Pegel in dB, ISO-Mittenfrequenzen von 25 Hz bis 20 kHz. */
std::vector<double> thirdOctaveDb (const juce::AudioBuffer<float>& b, int channel,
                                   int from, int count, std::vector<double>& centres)
{
    constexpr int order = 15;                 // 32768 Punkte
    constexpr int fftSize = 1 << order;

    juce::dsp::FFT fft (order);
    std::vector<float> data ((size_t) fftSize * 2, 0.0f);

    const int n = juce::jmin (count, fftSize);

    for (int i = 0; i < n; ++i)
    {
        const int idx = from + i;

        if (idx < 0 || idx >= b.getNumSamples())
            continue;

        // Hann-Fenster
        const auto w = 0.5f - 0.5f * (float) std::cos (2.0 * juce::MathConstants<double>::pi * i / (n - 1));
        data[(size_t) i] = b.getSample (channel, idx) * w;
    }

    fft.performFrequencyOnlyForwardTransform (data.data());

    centres.clear();
    std::vector<double> bands;

    for (int k = -16; k <= 13; ++k)           // 25 Hz .. 20 kHz
    {
        const double centre = 1000.0 * std::pow (10.0, (double) k / 10.0);
        const double lower  = centre / std::pow (2.0, 1.0 / 6.0);
        const double upper  = centre * std::pow (2.0, 1.0 / 6.0);

        if (upper >= sampleRate * 0.5)
            break;

        const int binLow  = juce::jmax (1, (int) std::floor (lower * fftSize / sampleRate));
        const int binHigh = juce::jmin (fftSize / 2 - 1, (int) std::ceil (upper * fftSize / sampleRate));

        double energy = 0.0;

        for (int bin = binLow; bin <= binHigh; ++bin)
            energy += (double) data[(size_t) bin] * (double) data[(size_t) bin];

        centres.push_back (centre);
        bands.push_back (10.0 * std::log10 (juce::jmax (1.0e-12, energy)));
    }

    return bands;
}

// -------------------------------------------------------------------------
// Rendern
// -------------------------------------------------------------------------
juce::AudioBuffer<float> renderThroughMode (const juce::AudioBuffer<float>& input,
                                            const ModeParams& params)
{
    DistortionEngine engine;
    engine.prepare (sampleRate, blockSize, numChannels);
    engine.setParameters (params, true);

    juce::AudioBuffer<float> out;
    out.makeCopyOf (input);

    juce::AudioBuffer<float> scratch (numChannels, blockSize);
    const int length = out.getNumSamples();

    for (int start = 0; start < length; start += blockSize)
    {
        const int n = juce::jmin (blockSize, length - start);

        juce::AudioBuffer<float> view (scratch.getArrayOfWritePointers(), numChannels, n);

        for (int ch = 0; ch < numChannels; ++ch)
            view.copyFrom (ch, 0, out, ch, start, n);

        engine.process (view);

        for (int ch = 0; ch < numChannels; ++ch)
            out.copyFrom (ch, start, view, ch, 0, n);
    }

    return out;
}

struct Candidate
{
    const char* name;
    const char* referenceFile;
    const char* original;
    ModeParams  params;
};

void compare (const Candidate& c, const juce::AudioBuffer<float>& input)
{
    const auto file = referenceDir().getChildFile (c.referenceFile);

    std::printf ("\n--- %s  (Vorlage: %s) ---\n", c.name, c.original);

    if (! file.existsAsFile())
    {
        std::printf ("  Referenz fehlt: %s\n", file.getFileName().toRawUTF8());
        std::printf ("  Bitte tests/reference/input.wav in FL Studio durch %s rendern\n"
                     "  (Preset-Defaults) und das Ergebnis unter diesem Namen ablegen.\n", c.original);
        return;
    }

    juce::AudioBuffer<float> reference;
    double referenceRate = 0.0;

    if (! readWav (file, reference, referenceRate))
    {
        std::printf ("  Referenz nicht lesbar: %s\n", file.getFullPathName().toRawUTF8());
        return;
    }

    if (! juce::approximatelyEqual (referenceRate, sampleRate))
    {
        std::printf ("  Referenz hat %.0f Hz, erwartet werden %.0f Hz - uebersprungen.\n",
                     referenceRate, sampleRate);
        return;
    }

    const auto ours = renderThroughMode (input, c.params);

    const int offset = findOffset (ours, reference, drumsStart, 36000, 4096);

    // Der Wert ist relativ: FL-Latenz minus unsere eigene. Bei 65 Samples
    // Eigenlatenz und einem um 137 Samples spaeteren FL-File stehen hier 72.
    std::printf ("  Zeitversatz der Referenz: %+d Samples (relativ zu unserem Rendering)\n", offset);

    const int toneFrom  = toneStart + 8192;
    const int toneCount = 48 * 500;

    const auto ourLevel = rmsDb (ours,      0, toneFrom, toneCount);
    const auto refLevel = rmsDb (reference, 0, toneFrom + offset, toneCount);

    std::printf ("  Pegel bei 1 kHz:   wir %+7.2f dB   FL %+7.2f dB   Differenz %+6.2f dB\n",
                 ourLevel, refLevel, ourLevel - refLevel);

    const auto ourThd = thdPercent (ours,      0, toneFrom, toneCount);
    const auto refThd = thdPercent (reference, 0, toneFrom + offset, toneCount);

    std::printf ("  THD bei 1 kHz:     wir %7.3f %%   FL %7.3f %%   Verhaeltnis %5.2fx\n",
                 ourThd, refThd, refThd > 1.0e-6 ? ourThd / refThd : 0.0);

    // Turbo: die Kleinsignal-Verstaerkung beider Typen mitmessen. Typ A hebt
    // nach der Formel aus §4 um k/tanh(k) an, Typ B laeuft mit Unity - ob das
    // Original das auch tut, zeigt der Vergleich mit derselben Zahl aus FL.
    if (c.params.mode == (int) Mode::fastDist)
    {
        juce::AudioBuffer<float> tiny (numChannels, toneLength);

        for (int n = 0; n < toneLength; ++n)
        {
            const auto v = 0.001f * (float) std::sin (2.0 * juce::MathConstants<double>::pi
                                                      * toneFrequency * n / sampleRate);

            for (int ch = 0; ch < numChannels; ++ch)
                tiny.setSample (ch, n, v);
        }

        std::printf ("  Kleinsignal-Verstaerkung (Sinus 1 kHz @ -60 dBFS):\n");

        for (int type = 0; type < 2; ++type)
        {
            auto params = c.params;
            params.fdType = type;

            const auto run  = renderThroughMode (tiny, params);
            const auto gain = toneAmplitude (run, 0, toneFrequency, 8192, 48 * 400) / 0.001;

            std::printf ("    Typ %c: x%.3f (%+.2f dB)\n", type == 0 ? 'A' : 'B',
                         gain, 20.0 * std::log10 (juce::jmax (1.0e-9, gain)));
        }

        std::printf ("    Zum Vergleich in FL: denselben Ton durch Turbo schicken und\n"
                     "    den Ausgangspegel bei Typ A und B gegeneinander halten.\n");
    }

    std::vector<double> centres, refCentres;
    const auto ourBands = thirdOctaveDb (ours,      0, sweepStart, sweepLength, centres);
    const auto refBands = thirdOctaveDb (reference, 0, sweepStart + offset, sweepLength, refCentres);

    std::printf ("  Terzband-Differenz (wir minus FL), Sweep-Abschnitt:\n");

    double worst = 0.0;
    double worstAt = 0.0;
    double sumSquares = 0.0;

    for (size_t i = 0; i < ourBands.size() && i < refBands.size(); ++i)
    {
        const auto diff = ourBands[i] - refBands[i];
        sumSquares += diff * diff;

        if (std::abs (diff) > std::abs (worst))
        {
            worst = diff;
            worstAt = centres[i];
        }

        if (i % 3 == 0)
            std::printf ("    %8.0f Hz  %+7.2f dB\n", centres[i], diff);
    }

    const auto count = (double) juce::jmin (ourBands.size(), refBands.size());
    std::printf ("  Groesste Abweichung %+6.2f dB bei %.0f Hz, quadratisches Mittel %.2f dB\n",
                 worst, worstAt, std::sqrt (sumSquares / juce::jmax (1.0, count)));
}
} // namespace

int main()
{
    std::printf ("\nMicrowaveCompare - Modi gegen die FL-Vorlagen (SPEC §6)\n");

    const auto input = makeTestSignal();
    const auto inputFile = referenceDir().getChildFile ("input.wav");

    if (! inputFile.existsAsFile())
    {
        if (writeWav (inputFile, input))
            std::printf ("\nTestsignal geschrieben: %s\n  %d Samples, %.1f s: 1 kHz Sinus, "
                         "Sweep 20 Hz - 20 kHz, synthetische Perkussion\n",
                         inputFile.getFullPathName().toRawUTF8(),
                         totalLength, (double) totalLength / sampleRate);
        else
            std::printf ("\nKonnte das Testsignal nicht schreiben: %s\n",
                         inputFile.getFullPathName().toRawUTF8());
    }
    else
    {
        std::printf ("\nTestsignal vorhanden: %s\n", inputFile.getFileName().toRawUTF8());
    }

    // Preset-Defaults nach SPEC §3
    Candidate candidates[3];

    candidates[0] = { "Modus 2 - Turbo", "fastdist_fl.wav", "Fruity Fast Dist", {} };
    candidates[0].params.mode      = (int) Mode::fastDist;
    candidates[0].params.preGainDb = 0.0f;

    candidates[1] = { "Modus 4 - Deep Heat", "thermalclip_fl.wav", "Thermal Clip 1.2", {} };
    candidates[1].params.mode      = (int) Mode::thermalClip;
    candidates[1].params.preGainDb = 0.0f;

    candidates[2] = { "Modus 5 - Blackout", "blackout_fl.wav", "Solar Eclipse 1.8", {} };
    candidates[2].params.mode      = (int) Mode::blackout;
    candidates[2].params.preGainDb = 0.0f;

    int missing = 0;

    for (const auto& c : candidates)
    {
        if (! referenceDir().getChildFile (c.referenceFile).existsAsFile())
            ++missing;

        compare (c, input);
    }

    std::printf ("\n");

    if (missing > 0)
        std::printf ("%d von 3 Referenzen fehlen. Die Modi 2, 4 und 5 sind damit freie\n"
                     "Nachbauten - nicht gegen die Vorlagen verifiziert, alle sieben\n"
                     "Annahmen aus SPEC §6 offen.\n\n", missing);
    else
        std::printf ("Alle Referenzen vorhanden - die sechs Annahmen aus §6 lassen sich\n"
                     "jetzt einzeln nachziehen.\n\n");

    return 0;
}
