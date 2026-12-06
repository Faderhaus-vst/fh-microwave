#include "Fonts.h"
#include "BinaryData.h"

namespace fonts
{
namespace
{
struct Faces
{
    juce::Typeface::Ptr barlow500, barlow600, barlow700, barlow800, share, orbitron, vt323, pacifico;

    Faces()
    {
        auto load = [] (const void* d, int n) { return juce::Typeface::createSystemTypefaceFor (d, (size_t) n); };
        barlow500 = load (BinaryData::BarlowCondensedMedium_ttf,    BinaryData::BarlowCondensedMedium_ttfSize);
        barlow600 = load (BinaryData::BarlowCondensedSemiBold_ttf,  BinaryData::BarlowCondensedSemiBold_ttfSize);
        barlow700 = load (BinaryData::BarlowCondensedBold_ttf,      BinaryData::BarlowCondensedBold_ttfSize);
        barlow800 = load (BinaryData::BarlowCondensedExtraBold_ttf, BinaryData::BarlowCondensedExtraBold_ttfSize);
        share     = load (BinaryData::ShareTechMonoRegular_ttf,     BinaryData::ShareTechMonoRegular_ttfSize);
        orbitron  = load (BinaryData::OrbitronVariable_ttf,         BinaryData::OrbitronVariable_ttfSize);
        vt323     = load (BinaryData::VT323Regular_ttf,             BinaryData::VT323Regular_ttfSize);
        pacifico  = load (BinaryData::PacificoRegular_ttf,          BinaryData::PacificoRegular_ttfSize);
    }
};

const Faces& faces()
{
    static const Faces f;
    return f;
}

juce::Font make (const juce::Typeface::Ptr& face, float px)
{
    return juce::Font (juce::FontOptions (face).withPointHeight (px));
}
}

juce::Font barlow (int weight, float px)
{
    const auto& f = faces();
    if (weight <= 500) return make (f.barlow500, px);
    if (weight <= 600) return make (f.barlow600, px);
    if (weight <= 700) return make (f.barlow700, px);
    return make (f.barlow800, px);
}

juce::Font shareTech (float px) { return make (faces().share, px); }
juce::Font orbitron (float px)  { return make (faces().orbitron, px); }
juce::Font vt323 (float px)     { return make (faces().vt323, px); }
juce::Font pacifico (float px)  { return make (faces().pacifico, px); }

float orbitronWeight (int cssWeight, float px)
{
    // Orbitron Regular hat bei 400 etwa 0,085 em Strich, Black (900) etwa 0,2 em.
    // Linear dazwischen; der Strich wird um die Kontur gelegt, zaehlt also doppelt.
    const auto extraEm = juce::jmax (0.0f, (float) (cssWeight - 400) / 500.0f * 0.115f);
    return extraEm * px;
}
}

namespace textures
{
namespace
{
const paint::Texture& load (const void* data, int size)
{
    // Wird nur vom Nachrichten-Thread benutzt; statische Initialisierung ist threadsicher.
    auto* t = new paint::Texture (paint::Texture::fromImage (juce::ImageFileFormat::loadFrom (data, (size_t) size)));
    return *t;
}
}

const paint::Texture& brushed()   { static const auto& t = load (BinaryData::brushed_png,   BinaryData::brushed_pngSize);   return t; }
const paint::Texture& grain()     { static const auto& t = load (BinaryData::grain_png,     BinaryData::grain_pngSize);     return t; }
const paint::Texture& scratches() { static const auto& t = load (BinaryData::scratches_png, BinaryData::scratches_pngSize); return t; }
const paint::Texture& smudge()    { static const auto& t = load (BinaryData::smudge_png,    BinaryData::smudge_pngSize);    return t; }
const paint::Texture& soot()      { static const auto& t = load (BinaryData::soot_png,      BinaryData::soot_pngSize);      return t; }

juce::Image image (const char* name)
{
    int size = 0;
    const auto resource = juce::String (name) + "_png";
    if (auto* data = BinaryData::getNamedResource (resource.toRawUTF8(), size))
        return juce::ImageFileFormat::loadFrom (data, (size_t) size);
    return {};
}
}
