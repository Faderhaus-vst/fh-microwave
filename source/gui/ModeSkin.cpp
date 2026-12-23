#include "ModeSkin.h"
#include "Devices.h"

namespace modeskin
{
const ModeSkin modes[6] =
{
    { "CLIPPER", { "Soft", "Hard" }, pid::clipCurve,
      { { "Thresh", pid::clipThreshold, Format::decibels },
        { "Mix",    pid::clipMix,       Format::percent },
        { "Out",    pid::clipOutput,    Format::decibels } } },

    { "TURBO", { "A", "B" }, pid::fdType,
      { { "Thres", pid::fdThres, Format::percent },
        { "Mix",   pid::fdMix,   Format::percent },
        { "Post",  pid::fdPost,  Format::percent } } },

    { "TUBE AMP", { "A", "AB" }, pid::taClass,
      { { "Heat", pid::taHeat, Format::percent },
        { "Bias", pid::taBias, Format::bias },
        { "Tone", pid::taTone, Format::decibels } } },

    { "DEEP HEAT", { "Hard", "Soft" }, pid::tcCurve,
      { { "Detail",  pid::tcDetail, Format::percent },
        { "Low Cut", pid::tcLowCut, Format::frequency },
        { "Sub",     pid::tcSub,    Format::percent } } },

    { "BLACKOUT", { "Hard", "Soft" }, pid::boCurve,
      { { "Detail",  pid::boDetail, Format::percent },
        { "Low Cut", pid::boLowCut, Format::frequency },
        { "Crush",   pid::boCrush,  Format::percent } } },

    { "WAVEFOLD", { "Sine", "Tri" }, pid::wfShape,
      { { "Fold",   pid::wfFold,   Format::percent },
        { "Squash", pid::wfSquash, Format::percent },
        { "Kick",   pid::wfKick,   Format::percent } } },
};

juce::String formatValue (double value, Format format)
{
    switch (format)
    {
        case Format::decibels:
        {
            const auto rounded = juce::roundToInt (value * 10.0) / 10.0;
            const juce::String sign = rounded > 0.0 ? juce::String ("+") : rounded < 0.0 ? device::minus() : juce::String();
            return sign + juce::String (std::abs (rounded), 1) + " dB";
        }

        case Format::percent:
            return juce::String (juce::roundToInt (value)) + " %";

        case Format::frequency:
        {
            if (value >= 1000.0)
            {
                auto text = juce::String (value / 1000.0, 2);
                while (text.endsWithChar ('0')) text = text.dropLastCharacters (1);
                if (text.endsWithChar ('.'))    text = text.dropLastCharacters (1);
                return text + " kHz";
            }

            return juce::String (juce::roundToInt (value)) + " Hz";
        }

        case Format::bias:
        {
            const auto percent = juce::roundToInt (value);
            const juce::String tag = value < 45.0 ? "COLD " : value > 55.0 ? "HOT " : "";
            return tag + juce::String (percent) + " %";
        }
    }

    return {};
}

juce::String vfdStatus (int mode, bool flipRight, double preGainDb,
                        double knob1, double knob2, double knob3)
{
    const auto& m = modes[juce::jlimit (0, 5, mode)];
    const juce::String flip = juce::String (m.flipLabels[flipRight ? 1 : 0]).toUpperCase();
    const auto drive = "+" + juce::String (preGainDb, 1) + " dB";

    switch (mode)
    {
        case 0: return flip + " " + juce::String::fromUTF8 ("\xc2\xb7") + " " + drive
                     + " " + juce::String::fromUTF8 ("\xc2\xb7") + " TH " + juce::String (knob1, 1);

        case 1: return "TYPE " + flip + " " + juce::String::fromUTF8 ("\xc2\xb7") + " " + drive
                     + " " + juce::String::fromUTF8 ("\xc2\xb7") + " TH " + juce::String (juce::roundToInt (knob1)) + " %";

        case 2:
        {
            // Simulierte Roehrentemperatur, reine Anzeige (SPEC §4)
            const auto driveNorm = juce::jlimit (0.0, 1.0, preGainDb / 30.0);
            const auto celsius = juce::roundToInt (38.0 + 300.0 * driveNorm * (0.5 + 0.5 * knob1 * 0.01));
            return "CLASS " + flip + " " + juce::String::fromUTF8 ("\xc2\xb7") + " " + drive
                 + " " + juce::String::fromUTF8 ("\xc2\xb7") + " " + juce::String (celsius)
                 + " " + juce::String::fromUTF8 ("\xc2\xb0") + "C";
        }

        case 3: return flip + " " + juce::String::fromUTF8 ("\xc2\xb7") + " " + drive
                     + " " + juce::String::fromUTF8 ("\xc2\xb7") + " LC " + formatValue (knob2, Format::frequency);

        case 5: return flip + " " + juce::String::fromUTF8 ("\xc2\xb7") + " " + drive
                     + " " + juce::String::fromUTF8 ("\xc2\xb7") + " FOLD " + juce::String (juce::roundToInt (knob1)) + " %";

        default: return flip + " " + juce::String::fromUTF8 ("\xc2\xb7") + " " + drive
                      + " " + juce::String::fromUTF8 ("\xc2\xb7") + " CRUSH " + juce::String (juce::roundToInt (knob3)) + " %";
    }
}
} // namespace modeskin
