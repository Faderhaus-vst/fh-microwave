#pragma once

#include "Biquad.h"

/**
    Tilt-EQ um eine Mittenfrequenz: High-Shelf um +g/2, Low-Shelf um -g/2.
    Positives g macht heller, negatives waermer. Modus 3 nutzt das als Tone
    (SPEC §4, ±6 dB um 1 kHz).

    Zustand liegt pro Kanal in den beiden Shelves. Eine Instanz gehoert genau
    einer Signalkette.
*/
class TiltEq
{
public:
    void prepare (double newSampleRate, int numChannels, float newCentreHz)
    {
        sampleRate = newSampleRate;
        centreHz   = newCentreHz;

        low.prepare (numChannels);
        high.prepare (numChannels);

        setGainDb (0.0f);
    }

    void reset() noexcept
    {
        low.reset();
        high.reset();
    }

    /** Nur aufrufen, wenn sich der Wert wirklich geaendert hat - die
        Koeffizienten kosten ein paar Wurzeln. Allokiert nicht. */
    void setGainDb (float gainDb) noexcept
    {
        high.setCoeffs (biquad::highShelf (sampleRate, centreHz,  gainDb * 0.5f));
        low .setCoeffs (biquad::lowShelf  (sampleRate, centreHz, -gainDb * 0.5f));
    }

    float processSample (int channel, float x) noexcept
    {
        return high.processSample (channel, low.processSample (channel, x));
    }

private:
    BiquadFilter low, high;
    double sampleRate = 44100.0;
    float  centreHz   = 1000.0f;
};

/**
    Ein einzelnes Shelf mit gemerkten Einstellungen - die Modi 4 und 5 bauen
    ihre Color-EQs daraus. Rechnet Koeffizienten nur neu, wenn sich Frequenz
    oder Gain tatsaechlich bewegt haben.
*/
class ShelfFilter
{
public:
    enum class Type { low, high };

    void prepare (double newSampleRate, int numChannels, Type newType)
    {
        sampleRate = newSampleRate;
        type       = newType;

        filter.prepare (numChannels);

        lastFreqHz = -1.0f;      // erzwingt das erste Rechnen
        lastGainDb = -1000.0f;
        update (1000.0f, 0.0f);
    }

    void reset() noexcept { filter.reset(); }

    void update (float freqHz, float gainDb) noexcept
    {
        if (juce::approximatelyEqual (freqHz, lastFreqHz)
            && juce::approximatelyEqual (gainDb, lastGainDb))
            return;

        lastFreqHz = freqHz;
        lastGainDb = gainDb;

        filter.setCoeffs (type == Type::low
                              ? biquad::lowShelf  (sampleRate, freqHz, gainDb)
                              : biquad::highShelf (sampleRate, freqHz, gainDb));
    }

    float processSample (int channel, float x) noexcept
    {
        return filter.processSample (channel, x);
    }

private:
    BiquadFilter filter;
    Type   type       = Type::low;
    double sampleRate = 44100.0;
    float  lastFreqHz = -1.0f;
    float  lastGainDb = -1000.0f;
};

/**
    Ein Tiefpass oder Hochpass mit derselben Umrechnungs-Sperre. Modus 4
    braucht davon mehrere unabhaengige - Sub-Pfad, Residuum-Bandpass - und
    jede Verwendung bekommt ihre eigene Instanz.
*/
class SweepableFilter
{
public:
    enum class Type { lowPass, highPass };

    void prepare (double newSampleRate, int numChannels, Type newType, float q = 0.70710678f)
    {
        sampleRate = newSampleRate;
        type       = newType;
        quality    = q;

        filter.prepare (numChannels);

        lastFreqHz = -1.0f;
        update (1000.0f);
    }

    void reset() noexcept { filter.reset(); }

    void update (float freqHz) noexcept
    {
        if (juce::approximatelyEqual (freqHz, lastFreqHz))
            return;

        lastFreqHz = freqHz;

        filter.setCoeffs (type == Type::lowPass
                              ? biquad::lowPass  (sampleRate, freqHz, quality)
                              : biquad::highPass (sampleRate, freqHz, quality));
    }

    float processSample (int channel, float x) noexcept
    {
        return filter.processSample (channel, x);
    }

private:
    BiquadFilter filter;
    Type   type       = Type::lowPass;
    double sampleRate = 44100.0;
    float  quality    = 0.70710678f;
    float  lastFreqHz = -1.0f;
};
