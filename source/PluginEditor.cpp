#include "PluginEditor.h"
#include "Presets.h"

namespace
{
constexpr float renderScale = 2.0f;         // statische Bilder doppelt aufgeloest (Retina)
constexpr int frameRate = 30;
constexpr float spinDegPerSecond = 40.0f;   // 360 Grad in 9 s
}

// ═══ Bausteine ═════════════════════════════════════════════════════════════
MicrowaveAudioProcessorEditor::Knob::Knob()
{
    setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
    setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    setMouseDragSensitivity (200);
}

void MicrowaveAudioProcessorEditor::Cavity::setMode (int m)
{
    if (m == mode)
        return;
    mode = m;
    const auto& l = device::layout (m);
    renderer.setup (juce::roundToInt (l.window.getWidth()), juce::roundToInt (l.window.getHeight()),
                    l.interior, l.symbol, renderScale);
    overlay = device::renderWindowOverlay (m, renderScale);
    repaint();
}

void MicrowaveAudioProcessorEditor::Cavity::paint (juce::Graphics& g)
{
    if (mode < 0)
        return;
    const auto& l = device::layout (mode);
    const auto box = getLocalBounds().toFloat();
    g.reduceClipRegion (paint::roundRect (box, l.windowRadius));
    renderer.render (g, state);
    device::drawCoil (g, mode, state.time, state.active);
    g.drawImage (overlay, box);
}

// ═══ Editor ════════════════════════════════════════════════════════════════
MicrowaveAudioProcessorEditor::MicrowaveAudioProcessorEditor (MicrowaveAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    setOpaque (true);
    addAndMakeVisible (cavity);
    cavity.setInterceptsMouseClicks (false, false);

    for (auto& k : knobs)
    {
        addAndMakeVisible (k);
        k.onValueChange = [this] { refresh(); };
    }
    addAndMakeVisible (preGain);
    preGain.onValueChange = [this] { refresh(); };
    preGainAttachment = std::make_unique<SliderAttachment> (processorRef.apvts, pid::preGain, preGain);
    // Die Skala 0..30 im Entwurf ist gleichmaessig (Zeitschaltuhr: 5 dB je 45 Grad). Der Parameter
    // selbst hat fuer den Host eine Mitte bei 12 dB; am Regler zaehlt die gleichmaessige Skala.
    preGain.setNormalisableRange ({ 0.0, 30.0, 0.01 });
    if (auto* param = processorRef.apvts.getParameter (pid::preGain))
        preGain.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));

    // Modus ueber eine unsichtbare ComboBox
    for (const auto& m : modeskin::modes)
        modeProxy.addItem (m.name, modeProxy.getNumItems() + 1);
    addChildComponent (modeProxy);
    modeProxy.onChange = [this] { bindMode (modeProxy.getSelectedItemIndex()); };

    for (auto* b : { &prevMode, &nextMode, &flip, &preset })
        addAndMakeVisible (b);

    prevMode.onClick = [this] { modeProxy.setSelectedItemIndex ((modeProxy.getSelectedItemIndex() + device::numDevices - 1) % device::numDevices, juce::sendNotificationSync); };
    nextMode.onClick = [this] { modeProxy.setSelectedItemIndex ((modeProxy.getSelectedItemIndex() + 1) % device::numDevices, juce::sendNotificationSync); };
    for (auto* b : { &prevMode, &nextMode })
        b->onStateChange = [this] { repaint (panelArea()); };

    // Kippschalter ebenfalls ueber eine unsichtbare ComboBox
    addChildComponent (flipProxy);
    flipProxy.onChange = [this] { refresh(); };
    flip.onClick = [this]
    {
        flipProxy.setSelectedItemIndex (flipProxy.getSelectedItemIndex() == 1 ? 0 : 1, juce::sendNotificationSync);
    };

    // Bypass: unsichtbarer ToggleButton am Bypass-Parameter
    bypass.setAlpha (0.0f);
    addAndMakeVisible (bypass);
    bypass.onStateChange = [this] { updateRunning(); refresh(); };
    bypassAttachment = std::make_unique<ButtonAttachment> (processorRef.apvts, pid::bypass, bypass);

    preset.onClick = [this] { showPresetMenu(); };
    applyTitles();

    setSize (designWidth, designHeight);
    modeAttachment = std::make_unique<ComboBoxAttachment> (processorRef.apvts, pid::mode, modeProxy);
    if (boundMode < 0)
        bindMode (modeProxy.getSelectedItemIndex());
    updateRunning();
}

MicrowaveAudioProcessorEditor::~MicrowaveAudioProcessorEditor()
{
    stopTimer();
}

void MicrowaveAudioProcessorEditor::applyTitles()
{
    // Namen fuer Screenreader, in der aktuellen Sprache
    preGain.setTitle (pb::tr ("param.preGain"));
    prevMode.setTitle (pb::tr ("title.prevMode"));
    nextMode.setTitle (pb::tr ("title.nextMode"));
    flip.setTitle (pb::tr ("title.switch"));
    bypass.setTitle (pb::tr ("kit.bypass"));
    preset.setTitle (pb::tr ("title.preset"));
}

void MicrowaveAudioProcessorEditor::languageChanged()
{
    // "MODE n / 5" steckt in den vorgerenderten Geraetebildern: neu rendern
    for (auto& image : staticImages)
        image = {};
    applyTitles();
    if (boundMode >= 0)
        bindMode (boundMode);
    repaint();
}

juce::Rectangle<int> MicrowaveAudioProcessorEditor::panelArea() const
{
    return { 630, 0, 230, designHeight };
}

void MicrowaveAudioProcessorEditor::bindMode (int modeIndex)
{
    boundMode = juce::jlimit (0, device::numDevices - 1, modeIndex);
    const auto& m = modeskin::modes[boundMode];

    for (int i = 0; i < 3; ++i)
    {
        knobAttachments[i].reset();
        knobAttachments[i] = std::make_unique<SliderAttachment> (processorRef.apvts, m.knobs[i].paramID, knobs[i]);
        if (auto* param = processorRef.apvts.getParameter (m.knobs[i].paramID))
            knobs[i].setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
        knobs[i].setTitle (m.knobs[i].label);

        // Low Cut im Entwurf rein logarithmisch (317 Hz bei 40 % des Drehwegs)
        if (m.knobs[i].format == modeskin::Format::frequency)
            knobs[i].setNormalisableRange ({ 20.0, 20000.0,
                                             [] (double s, double e, double p) { return s * std::pow (e / s, p); },
                                             [] (double s, double e, double v) { return std::log (v / s) / std::log (e / s); },
                                             [] (double, double, double v) { return std::round (v); } });
    }

    flipAttachment.reset();
    flipProxy.clear (juce::dontSendNotification);
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (processorRef.apvts.getParameter (m.flipParam)))
        flipProxy.addItemList (choice->choices, 1);
    flipAttachment = std::make_unique<ComboBoxAttachment> (processorRef.apvts, m.flipParam, flipProxy);

    if (staticImages[boundMode].isNull())
        staticImages[boundMode] = device::renderStatic (boundMode, renderScale);

    cavity.setMode (boundMode);
    resized();
    refresh();
    repaint();
}

void MicrowaveAudioProcessorEditor::refresh()
{
    if (boundMode < 0)
        return;

    cavity.state.preGainDb = (float) preGain.getValue();
    cavity.state.active = ! bypass.getToggleState();
    cavity.repaint();
    repaint (panelArea());
}

void MicrowaveAudioProcessorEditor::updateRunning()
{
    const auto active = ! bypass.getToggleState();
    cavity.state.active = active;
    if (active && ! frozenTime)
    {
        if (! isTimerRunning())
        {
            lastTick = juce::Time::getMillisecondCounterHiRes();
            startTimerHz (frameRate);
        }
    }
    else
        stopTimer();
}

void MicrowaveAudioProcessorEditor::timerCallback()
{
    const auto now = juce::Time::getMillisecondCounterHiRes();
    const auto dt = (float) juce::jlimit (0.0, 0.2, (now - lastTick) / 1000.0);
    lastTick = now;

    animTime += dt;
    spin = std::fmod (spin + spinDegPerSecond * dt, 360.0f);
    cavity.state.time = animTime;
    cavity.state.spinDeg = spin;
    cavity.repaint();

    if (boundMode == 4)
        repaint (device::layout (4).display.expanded (2).toNearestInt());

    // Programmwechsel vom Host ist kein Parameter, deshalb hier nachsehen
    if (processorRef.getCurrentProgram() != shownProgram)
        repaint (device::layout (boundMode).preset.expanded (2).toNearestInt());
}

void MicrowaveAudioProcessorEditor::setAnimationTime (float seconds, float spinDegrees)
{
    frozenTime = true;
    stopTimer();
    animTime = seconds;
    spin = spinDegrees;
    cavity.state.time = seconds;
    cavity.state.spinDeg = spinDegrees;
    cavity.repaint();
    repaint();
}

void MicrowaveAudioProcessorEditor::showPresetMenu()
{
    juce::PopupMenu menu;
    const auto current = processorRef.getCurrentProgram();
    for (int i = 0; i < processorRef.getNumPrograms(); ++i)
        menu.addItem (i + 1, juce::String (i + 1).paddedLeft ('0', 2) + "  " + processorRef.getProgramName (i), true, i == current);

    juce::Component::SafePointer<MicrowaveAudioProcessorEditor> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&preset),
                        [safe] (int result)
                        {
                            if (safe == nullptr || result <= 0)
                                return;
                            safe->processorRef.setCurrentProgram (result - 1);
                            safe->processorRef.updateHostDisplay (juce::AudioProcessor::ChangeDetails().withProgramChanged (true));
                            safe->repaint (safe->panelArea());
                        });
}

void MicrowaveAudioProcessorEditor::paint (juce::Graphics& g)
{
    if (boundMode < 0)
        return;

    g.drawImage (staticImages[boundMode], juce::Rectangle<float> (0, 0, (float) designWidth, (float) designHeight));

    const auto& m = modeskin::modes[boundMode];
    device::PanelState st;
    const auto right = flipProxy.getSelectedItemIndex() == 1;
    double v[3];
    for (int i = 0; i < 3; ++i)
    {
        v[i] = knobs[i].getValue();
        st.knob[i] = (float) knobs[i].valueToProportionOfLength (v[i]);
        st.knobText[i] = modeskin::formatValue (v[i], m.knobs[i].format);
    }
    const auto pg = preGain.getValue();
    st.preGain = (float) preGain.valueToProportionOfLength (pg);
    st.preGainText = "+" + juce::String (pg, 1);
    st.line1 = m.name;
    st.line2 = device::statusLine (boundMode, right, pg, v[0], v[1], v[2]);
    st.bypass = bypass.getToggleState();
    st.switchRight = right;
    shownProgram = processorRef.getCurrentProgram();
    st.presetText = device::presetLabel (shownProgram);
    st.time = animTime;
    st.prevDown = prevMode.isDown();
    st.nextDown = nextMode.isDown();

    device::drawPanel (g, boundMode, st);
}

void MicrowaveAudioProcessorEditor::resized()
{
    if (boundMode < 0)
        return;
    const auto& l = device::layout (boundMode);
    cavity.setBounds (l.window.toNearestInt());
    for (int i = 0; i < 3; ++i)
        knobs[i].setBounds (l.knobs[i].expanded (2).toNearestInt());
    preGain.setBounds (l.big.reduced (14).toNearestInt());
    prevMode.setBounds (l.prev.toNearestInt());
    nextMode.setBounds (l.next.toNearestInt());
    flip.setBounds (l.switchRow.expanded (0, 3).toNearestInt());
    preset.setBounds (l.preset.toNearestInt());
    bypass.setBounds (l.bypass.toNearestInt());
}
