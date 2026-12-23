/*
    Rendert den Editor offline in PNGs: alle sechs Geraete mit den Pre-Gain-
    Werten aus den Referenzdateien des Handoffs, dazu die Brennstufen des
    Garraums und den Bypass.

    Deterministisch: Zeit und Tellerwinkel werden fest gesetzt, nichts kommt
    von der Uhr. Zwei Laeufe desselben Binaries liefern dieselben Bilder.

    Aufruf: MicrowaveShots <ausgabeordner>
*/

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "ParameterIDs.h"
#include "PbI18n.h"
#include "gui/Garraum.h"
#include "gui/ModeSkin.h"

#include <cstdio>

namespace
{
int checks = 0, failures = 0;

void expect (bool ok, const juce::String& what)
{
    ++checks;
    if (! ok) ++failures;
    std::printf ("  [%s] %s\n", ok ? "OK  " : "FAIL", what.toRawUTF8());
}

void set (MicrowaveAudioProcessor& p, const char* id, float value)
{
    if (auto* param = dynamic_cast<juce::RangedAudioParameter*> (p.apvts.getParameter (id)))
        param->setValueNotifyingHost (param->convertTo0to1 (value));
}

bool save (const juce::Image& image, const juce::File& file)
{
    file.deleteFile();
    juce::PNGImageFormat png;
    std::unique_ptr<juce::FileOutputStream> stream (file.createOutputStream());
    return stream != nullptr && png.writeImageToStream (image, *stream);
}

juce::Image shot (MicrowaveAudioProcessor& p, float time, float spin, float scale)
{
    std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditorAndMakeActive());
    auto* ed = dynamic_cast<MicrowaveAudioProcessorEditor*> (editor.get());
    ed->setAnimationTime (time, spin);
    editor->setVisible (true);
    auto image = editor->createComponentSnapshot (editor->getLocalBounds(), false, scale);
    p.editorBeingDeleted (editor.get());
    editor.reset();
    return image;
}

void verifyBurnFormulas()
{
    std::printf ("\nBrennformeln (Garraum.html, renderVals)\n");
    auto near = [] (float a, float b) { return std::abs (a - b) < 1e-4f; };
    const auto cold = garraum::Burn::from (9.0f);       // 30 %
    expect (near (cold.heat, 0) && near (cold.burn, 0) && ! cold.gone, "30 %: kalt");
    const auto glow = garraum::Burn::from (13.95f);     // 46,5 % -> heat 0,5
    expect (near (glow.heat, 0.5f) && near (glow.burn, 0), "46,5 %: heat 0,5, noch kein Brand");
    const auto burn = garraum::Burn::from (21.75f);     // 72,5 % -> burn 0,5
    expect (near (burn.burn, 0.5f) && near (burn.mid, 1.0f) && ! burn.gone, "72,5 %: burn 0,5, Flammen am staerksten");
    const auto ash = garraum::Burn::from (24.75f);      // 82,5 % -> ash 0,5
    expect (near (ash.ash, 0.5f) && ! ash.gone, "82,5 %: Asche halb eingeblendet");
    const auto gone = garraum::Burn::from (25.5f);      // 85 %
    expect (gone.gone && near (gone.ash, 1.0f), "85 %: Karte weg, nur Asche");
}

void verifyTexts()
{
    std::printf ("\nTexte\n");
    expect (modeskin::formatValue (-6.0, modeskin::Format::decibels).endsWith ("6.0 dB"), "Threshold -6 dB: " + modeskin::formatValue (-6.0, modeskin::Format::decibels));
    expect (modeskin::formatValue (317.0, modeskin::Format::frequency) == "317 Hz", "Low Cut 317 Hz");
    expect (device::statusLine (3, false, 23.0, 21, 317, 50) == "HARD +23.0dB SUB 50%", "Deep Heat Statuszeile: " + device::statusLine (3, false, 23.0, 21, 317, 50));
    expect (device::statusLine (5, true, 12.0, 45, 80, 80) == juce::String::fromUTF8 ("TRI \xc2\xb7 +12.0 dB \xc2\xb7 FO 45%"), "Wavefold Statuszeile: " + device::statusLine (5, true, 12.0, 45, 80, 80));
    expect (device::presetLabel (17) == "18 TIN FOIL", "Preset 18 heisst im Display 18 TIN FOIL");
    expect (device::presetLabel (20) == "21 SMOKE ALARM", "Preset 21 heisst im Display 21 SMOKE ALARM");
    // Sprache: Display-Kurzname und Programmname folgen der Einstellung (Englisch Standard)
    pb::i18n::setLanguage (pb::Language::english, false);
    expect (device::presetLabel (4) == "05 QUICK", "Englisch: Preset 5 heisst im Display 05 QUICK");
    pb::i18n::setLanguage (pb::Language::german, false);
    expect (device::presetLabel (4) == "05 SCHNELL", "Deutsch: Preset 5 heisst im Display 05 SCHNELL");
    pb::i18n::setLanguage (pb::Language::english, false);
}

void verifyProgramNames (MicrowaveAudioProcessor& p)
{
    std::printf ("\nProgrammnamen\n");
    pb::i18n::setLanguage (pb::Language::english, false);
    expect (p.getProgramName (0) == "Defrost", "Englisch: Programm 1 = " + p.getProgramName (0));
    expect (p.apvts.getParameter (pid::mode)->getName (32) == "Mode", "Englisch: Parameter mode = Mode");
    pb::i18n::setLanguage (pb::Language::german, false);
    expect (p.getProgramName (1) == juce::String::fromUTF8 ("Aufw\xc3\xa4rmen"), "Deutsch: Programm 2 = " + p.getProgramName (1));
    expect (p.apvts.getParameter (pid::mode)->getName (32) == "Modus", "Deutsch: Parameter mode = Modus");
    pb::i18n::setLanguage (pb::Language::english, false);
}
}

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI gui;

    const auto outDir = argc > 1 ? juce::File::getCurrentWorkingDirectory().getChildFile (argv[1])
                                 : juce::File::getCurrentWorkingDirectory().getChildFile ("shots");
    outDir.createDirectory();

    // Bilder sind in Englisch (Standard), unabhaengig von der Einstellungsdatei - deterministisch.
    // Die Geraete zusaetzlich auf Deutsch als de-*.png.
    pb::i18n::setLanguage (pb::Language::english, false);

    MicrowaveAudioProcessor processor;
    processor.prepareToPlay (48000.0, 512);

    // Die sechs Geraete mit den Pre-Gain-Werten der Referenzdateien
    std::printf ("Geraete\n");
    const char* names[] = { "1-clipper", "2-turbo", "3-tube-amp", "4-deep-heat", "5-blackout", "6-wavefold" };
    const float gains[] = { 6.0f, 14.0f, 20.0f, 23.0f, 27.0f, 12.0f };
    const int programs[] = { 0, 4, 5, 11, 2, 16 };

    for (int mode = 0; mode < device::numDevices; ++mode)
    {
        processor.setCurrentProgram (programs[mode]);
        set (processor, pid::mode, (float) mode);
        set (processor, pid::preGain, gains[mode]);
        const auto image = shot (processor, 1.3f, 24.0f, 2.0f);
        const auto file = outDir.getChildFile (juce::String (names[mode]) + ".png");
        expect (save (image, file), juce::String (names[mode]) + ".png " + juce::String (image.getWidth()) + " x " + juce::String (image.getHeight()));

        pb::i18n::setLanguage (pb::Language::german, false);
        const auto imageDe = shot (processor, 1.3f, 24.0f, 2.0f);
        pb::i18n::setLanguage (pb::Language::english, false);
        expect (save (imageDe, outDir.getChildFile ("de-" + juce::String (names[mode]) + ".png")), "de-" + juce::String (names[mode]) + ".png");
    }

    // Brennstufen im Clipper
    std::printf ("\nBrennstufen\n");
    set (processor, pid::mode, 0.0f);
    for (auto db : { 0.0f, 12.0f, 15.0f, 18.5f, 20.0f, 21.5f, 23.0f, 24.5f, 26.0f, 30.0f })
    {
        set (processor, pid::preGain, db);
        const auto image = shot (processor, 0.9f, 40.0f, 1.0f);
        const auto file = outDir.getChildFile ("burn-" + juce::String (db, 1) + ".png");
        expect (save (image, file), file.getFileName());
    }

    // Bypass: Teller steht, Innenlicht aus, Lampe an
    std::printf ("\nBypass\n");
    set (processor, pid::preGain, 20.0f);
    set (processor, pid::bypass, 1.0f);
    for (int mode = 0; mode < device::numDevices; ++mode)
    {
        set (processor, pid::mode, (float) mode);
        const auto image = shot (processor, 0.0f, 0.0f, 1.0f);
        expect (save (image, outDir.getChildFile ("bypass-" + juce::String (mode + 1) + ".png")), "bypass-" + juce::String (mode + 1) + ".png");
    }
    set (processor, pid::bypass, 0.0f);

    // Zwei Laeufe muessen bitgleich sein
    {
        set (processor, pid::mode, 0.0f);
        set (processor, pid::preGain, 22.0f);
        const auto a = shot (processor, 2.0f, 77.0f, 1.0f);
        const auto b = shot (processor, 2.0f, 77.0f, 1.0f);
        int diff = 0;
        for (int y = 0; y < a.getHeight(); ++y)
            for (int x = 0; x < a.getWidth(); ++x)
                if (a.getPixelAt (x, y) != b.getPixelAt (x, y)) ++diff;
        std::printf ("\nDeterminismus\n");
        expect (diff == 0, "zwei Aufnahmen mit gleicher Zeit: " + juce::String (diff) + " abweichende Pixel");
    }

    verifyBurnFormulas();
    verifyTexts();
    verifyProgramNames (processor);

    std::printf ("\n%d von %d Pruefungen bestanden.\n\n", checks - failures, checks);
    return failures == 0 ? 0 : 1;
}
