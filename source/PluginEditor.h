#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "gui/Devices.h"
#include "gui/Garraum.h"
#include "gui/ModeSkin.h"

/**
    Die Oberflaeche aus dem Design-Handoff vom 17.11.2026: eigene
    Mikrowellengeraete, je Modus eines, und ein gemeinsamer Garraum mit der
    brennenden Sounddatei (SPEC §7).

    - **Kein direkter Parameterzugriff.** Jeder Wert kommt ueber ein Attachment.
      Modus und Kippschalter haengen an unsichtbaren ComboBoxen, Bypass an einem
      unsichtbaren ToggleButton; die sichtbaren Teile zeichnet der Editor selbst.
    - **Timer nur, wenn sich etwas bewegt.** Der Drehteller dreht, solange das
      Plugin aktiv ist (Bypass aus). Bei Bypass steht alles still, der Timer
      ebenfalls. Beim Schliessen des Editors endet er mit ihm.
    - Gehaeuse, Tuer und Bedienfeld sind je Modus einmal vorgerendert (2x).

    Fenster fest 860 x 480.

    Sprache (Englisch/Deutsch, Kit I18N.md): im Preset-Menue unter "Language" ("Sprache") und per Rechtsklick
    auf das Geraet. Die Wahl gilt fuer alle FH-Plugins (%APPDATA%\Faderhaus\settings.json).
*/
class MicrowaveAudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer,
                                      private pb::i18n::Listener
{
public:
    explicit MicrowaveAudioProcessorEditor (MicrowaveAudioProcessor&);
    ~MicrowaveAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Fuer Bildschirmfotos: Zeit und Tellerwinkel fest setzen (deterministisch). */
    void setAnimationTime (float seconds, float spinDegrees);

    static constexpr int designWidth = 860, designHeight = 480;

private:
    using SliderAttachment   = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment   = juce::AudioProcessorValueTreeState::ButtonAttachment;

    /** Regler ohne eigene Grafik - gezeichnet wird im Bedienfeld. */
    struct Knob : juce::Slider
    {
        Knob();
        void paint (juce::Graphics&) override {}
    };

    /** Klickflaeche ohne eigene Grafik. */
    struct HitArea : juce::Button
    {
        HitArea() : juce::Button ({}) {}
        void paintButton (juce::Graphics&, bool, bool) override {}
    };

    /** Der Garraum im Tuerfenster. */
    class Cavity : public juce::Component
    {
    public:
        void setMode (int mode);
        void paint (juce::Graphics&) override;

        garraum::State state;
        int mode = -1;
    private:
        garraum::Renderer renderer;
        juce::Image overlay;
    };

    void timerCallback() override;
    void languageChanged() override;
    void applyTitles();
    void bindMode (int modeIndex);
    void refresh();
    void updateRunning();
    void showPresetMenu();
    juce::Rectangle<int> panelArea() const;

    MicrowaveAudioProcessor& processorRef;

    Cavity cavity;
    Knob knobs[3], preGain;
    HitArea prevMode, nextMode, flip, preset;
    juce::ToggleButton bypass;

    juce::ComboBox modeProxy, flipProxy;
    std::unique_ptr<ComboBoxAttachment> modeAttachment, flipAttachment;
    std::unique_ptr<SliderAttachment> preGainAttachment, knobAttachments[3];
    std::unique_ptr<ButtonAttachment> bypassAttachment;

    juce::Image staticImages[device::numDevices];
    int boundMode = -1;
    int shownProgram = -1;

    double lastTick = 0;
    float animTime = 0, spin = 0;
    bool frozenTime = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MicrowaveAudioProcessorEditor)
};
