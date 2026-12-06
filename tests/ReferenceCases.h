#pragma once

/*
    Gemeinsame Grundlage fuer den Phase-1-Referenz-Buffer und den spaeteren
    Nullsummen-Test. Beide Seiten muessen exakt dieselben Faelle und exakt
    dasselbe Testsignal verwenden, sonst beweist der Vergleich nichts.

    Bewusst ohne JUCE-Typen, damit die Datei unabhaengig von der
    Engine-Struktur gueltig bleibt.
*/

#include <cmath>
#include <cstdint>

namespace ref
{
constexpr int    numChannels    = 2;
constexpr int    framesPerCase  = 4096;
constexpr int    blockSize      = 512;
constexpr int    rampAtSample   = 1024;   // hier wird auf die Zielwerte umgestellt
constexpr double sampleRate     = 48000.0;
constexpr int    fileMagic      = 0x4D575231;   // "MWR1"

/*  Latenz, mit der der Referenz-Buffer gerendert wurde: Phase 1 kannte nur den
    Clipper mit 4x Oversampling. Sobald die 8x-Modi dazukommen, steigt die
    Engine-Latenz auf das Maximum ueber alle Modi und der Clipper wird auf
    dieses Maximum verzoegert. Der Vergleich muss dann um genau diese Differenz
    ausgerichtet werden - das ist Versatz, keine Abweichung. Die Grenze bleibt
    exakt null.  */
constexpr int    refLatency     = 61;

enum Signal { sine = 0, sweep = 1, noise = 2, impulses = 3 };

/** Ein Testfall: Startwerte, Zielwerte (werden bei rampAtSample gesetzt), Signal. */
struct Case
{
    const char* name;
    int   signal;

    float preGainDb,  thresholdDb,  mix,  outputDb;
    int   curve;                       // 0 = Soft, 1 = Hard

    float preGainDb2, thresholdDb2, mix2, outputDb2;
    int   curve2;
};

// Die Faelle decken beide Kurven, beide Extreme von Mix, Parameter-Rampen und
// einen Kurvenwechsel im laufenden Betrieb ab.
constexpr Case cases[] =
{
    { "soft_statisch",   sine,     12.0f,  -6.0f, 1.0f,  0.0f, 0,   12.0f,  -6.0f, 1.0f,  0.0f, 0 },
    { "hard_statisch",   sine,     12.0f,  -6.0f, 1.0f,  0.0f, 1,   12.0f,  -6.0f, 1.0f,  0.0f, 1 },
    { "durchlass_unity", sine,      0.0f,   0.0f, 1.0f,  0.0f, 1,    0.0f,   0.0f, 1.0f,  0.0f, 1 },
    { "mix_null",        sine,     12.0f, -30.0f, 0.0f, -3.0f, 0,   12.0f, -30.0f, 0.0f, -3.0f, 0 },
    { "rampe_alle",      sweep,     3.0f, -24.0f, 0.2f, -9.0f, 0,   27.0f,  -2.0f, 0.9f,  6.0f, 0 },
    { "kurvenwechsel",   noise,    18.0f, -12.0f, 1.0f,  0.0f, 0,   18.0f, -12.0f, 1.0f,  0.0f, 1 },
    { "impulse_hart",    impulses, 24.0f, -18.0f, 1.0f, -6.0f, 1,   24.0f, -18.0f, 1.0f, -6.0f, 1 },
    { "extrem_rauschen", noise,    30.0f, -36.0f, 0.6f, 12.0f, 1,   30.0f, -36.0f, 0.6f, 12.0f, 1 },
};

constexpr int numCases = (int) (sizeof (cases) / sizeof (cases[0]));

/** Deterministischer Zufall - immer dieselbe Folge, auf jeder Plattform. */
inline float lcg (std::uint32_t& state)
{
    state = state * 1664525u + 1013904223u;
    return (float) ((double) (state >> 8) / (double) (1u << 24)) * 2.0f - 1.0f;
}

/** Erzeugt das Testsignal fuer einen Fall. Muss vollkommen reproduzierbar sein. */
inline float sampleAt (int signal, int channel, int n)
{
    const double t     = (double) n / sampleRate;
    const double phase = channel == 0 ? 0.0 : 0.37;      // Kanaele leicht versetzt
    const float  scale = channel == 0 ? 1.0f : 0.78f;

    switch (signal)
    {
        case sine:
            return scale * 0.6f * (float) std::sin (2.0 * 3.14159265358979323846 * 997.0 * t + phase);

        case sweep:
        {
            // Linearer Sweep 20 Hz -> 18 kHz ueber die Laenge des Falls
            const double dur  = (double) framesPerCase / sampleRate;
            const double f0   = 20.0, f1 = 18000.0;
            const double inst = f0 * t + 0.5 * (f1 - f0) / dur * t * t;
            return scale * 0.5f * (float) std::sin (2.0 * 3.14159265358979323846 * inst + phase);
        }

        case noise:
        {
            std::uint32_t s = 0x1234567u + (std::uint32_t) (channel * 7919)
                                         + (std::uint32_t) n * 2654435761u;
            return scale * 0.8f * lcg (s);
        }

        case impulses:
            return (n % 128) == (channel * 37) ? scale * 1.0f : 0.0f;

        default:
            return 0.0f;
    }
}
} // namespace ref
