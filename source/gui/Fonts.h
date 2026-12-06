#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "Paint.h"

/** Die eingebetteten Schriften (alle SIL OFL, Lizenzen in assets/fonts).
    Groessen sind CSS-Pixel (font-size), nicht JUCE-Hoehen. */
namespace fonts
{
juce::Font barlow (int weight, float px);     // 500, 600, 700, 800
juce::Font shareTech (float px);
juce::Font orbitron (float px);               // nur Regular (variable Schrift), Gewicht per fauxBold
juce::Font vt323 (float px);
juce::Font pacifico (float px);

/** Strichstaerke, mit der Orbitron Regular auf das gewuenschte CSS-Gewicht kommt. */
float orbitronWeight (int cssWeight, float px);
}

/** Die kachelbaren Texturen aus dem Handoff (assets/textures), einmal entpackt. */
namespace textures
{
const paint::Texture& brushed();
const paint::Texture& grain();
const paint::Texture& scratches();
const paint::Texture& smudge();
const paint::Texture& soot();
juce::Image image (const char* name);   // "soot" usw., als juce::Image
}
