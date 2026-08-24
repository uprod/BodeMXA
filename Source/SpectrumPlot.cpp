#include "SpectrumPlot.h"
#include "ManualStyle.h"
#include "BodeEngine.h"

namespace bodemxa
{

namespace
{
    constexpr float kFreqMin = 40.0f;
    constexpr float kFreqMax = 12000.0f;
    constexpr float kF0      = 220.0f;   // fondamentale de la serie de reference
    constexpr int   kPartials = 24;

    juce::String freqLabel (float f)
    {
        if (f >= 1000.0f)
            return juce::String (f / 1000.0f, 0) + "k";
        return juce::String ((int) f);
    }
}

SpectrumPlot::SpectrumPlot (BodeProcessor& proc)
    : processor (proc)
{
    auto& apvts = processor.getAPVTS();
    shift  = apvts.getRawParameterValue ("shift");
    stereo = apvts.getRawParameterValue ("stereo");

    setInterceptsMouseClicks (false, false);
}

void SpectrumPlot::paint (juce::Graphics& g)
{
    auto full = getLocalBounds().toFloat();
    auto caption = full.removeFromBottom (16.0f);
    auto box = full;

    const float shiftV  = shift->load();
    const float stereoV = stereo->load();
    const float shiftL  = BodeEngine::shiftForChannel (0, shiftV, stereoV);
    const float shiftR  = BodeEngine::shiftForChannel (1, shiftV, stereoV);

    auto xFor = [&box] (float f)
    {
        const float t = std::log (juce::jlimit (kFreqMin, kFreqMax, f) / kFreqMin)
                      / std::log (kFreqMax / kFreqMin);
        return box.getX() + 14.0f + t * (box.getWidth() - 28.0f);
    };
    const float floorY = box.getBottom() - 26.0f;
    auto yFor = [&box, floorY] (int partial)
    {
        // Hauteur = amplitude d'une serie en 1/k (dents de scie), en dB.
        const float db = -20.0f * std::log10 ((float) partial);
        const float t  = juce::jlimit (0.0f, 1.0f, -db / 30.0f);
        return juce::jmap (t, box.getY() + 26.0f, floorY - 12.0f);
    };

    // --- Grille : une decade par repere ---------------------------------------
    g.setColour (palette::inkFaint);
    for (const float f : { 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
        g.drawVerticalLine ((int) xFor (f), box.getY() + 1.0f, box.getBottom() - 1.0f);
    g.setColour (palette::inkMid.withAlpha (0.65f));
    g.drawHorizontalLine ((int) floorY, box.getX() + 1.0f, box.getRight() - 1.0f);

    // --- La serie de reference (encre) et la serie decalee (spot) --------------
    for (int k = 1; k <= kPartials; ++k)
    {
        const float fRef = (float) k * kF0;
        if (fRef > kFreqMax)
            break;
        const float top = yFor (k);

        // Reference : tige encre, anneau ouvert.
        const float xr = xFor (fRef);
        g.setColour (palette::ink.withAlpha (0.8f));
        g.drawLine (xr, floorY, xr, top, 1.1f);
        g.drawEllipse (xr - 2.4f, top - 2.4f, 4.8f, 4.8f, 1.1f);

        // Decalee : chaque partiel bouge du MEME nombre de hertz ; sous
        // zero, il se replie en |f|.
        float fShifted = fRef + shiftL;
        if (fShifted < 0.0f)
            fShifted = -fShifted;
        if (fShifted < kFreqMin || fShifted > kFreqMax)
            continue;

        const float xs = xFor (fShifted);
        g.setColour (palette::spot);
        g.drawLine (xs, floorY, xs, top, 1.6f);
        g.fillEllipse (xs - 2.4f, top - 2.4f, 4.8f, 4.8f);
    }

    // --- Echelles sur cartouches film -----------------------------------------
    auto drawFigure = [&g] (const juce::String& text, juce::Point<float> anchor,
                            juce::Justification just)
    {
        const auto font = fonts::mono (9.0f);
        const float tw  = juce::GlyphArrangement::getStringWidth (font, text);
        auto area = juce::Rectangle<float> (tw + 6.0f, 11.0f).withCentre (anchor);
        if (just.testFlags (juce::Justification::left))
            area.setX (anchor.x - 3.0f);
        else if (just.testFlags (juce::Justification::right))
            area.setX (anchor.x - tw - 3.0f);

        g.setColour (palette::film);
        g.fillRect (area);
        g.setFont (font);
        g.setColour (palette::inkMid);
        g.drawText (text, area, juce::Justification::centred);
    };

    for (const float f : { 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
        drawFigure (freqLabel (f), { xFor (f), box.getBottom() - 8.0f },
                    juce::Justification::centred);
    drawFigure ("Hz", { box.getRight() - 6.0f, box.getBottom() - 8.0f }, juce::Justification::right);

    // --- Legende : reference / decale, redondante en trait ---------------------
    {
        float lx = box.getX() + 16.0f;
        const float ly = box.getY() + 12.0f;
        g.setColour (palette::film);
        g.fillRect (juce::Rectangle<float> (lx - 5.0f, ly - 7.0f, 250.0f, 14.0f));

        g.setFont (fonts::mono (9.0f));
        g.setColour (palette::ink.withAlpha (0.8f));
        g.drawLine (lx, ly, lx + 12.0f, ly, 1.1f);
        g.setColour (palette::inkMid);
        g.drawText ("220 HZ SERIES", juce::Rectangle<float> (96.0f, 10.0f).withPosition (lx + 16.0f, ly - 5.0f),
                    juce::Justification::centredLeft);

        lx += 118.0f;
        g.setColour (palette::spot);
        g.drawLine (lx, ly, lx + 12.0f, ly, 1.6f);
        g.setColour (palette::inkMid);
        g.drawText ("SHIFTED", juce::Rectangle<float> (66.0f, 10.0f).withPosition (lx + 16.0f, ly - 5.0f),
                    juce::Justification::centredLeft);
    }

    // --- Tallies : les decalages reellement appliques par canal ----------------
    {
        g.setColour (palette::film);
        g.fillRect (juce::Rectangle<float> (box.getRight() - 166.0f, box.getY() + 4.0f, 160.0f, 30.0f));

        auto fmt = [] (float hz)
        {
            const juce::String sign = hz > 0.049f ? "+" : "";
            return std::abs (hz) >= 1000.0f ? sign + juce::String (hz / 1000.0f, 2) + " kHz"
                                            : sign + juce::String (hz, 1) + " Hz";
        };

        auto tally = juce::Rectangle<float> (156.0f, 12.0f)
                         .withPosition (box.getRight() - 162.0f, box.getY() + 6.0f);
        g.setFont (fonts::mono (10.0f));
        g.setColour (palette::inkMid);
        g.drawText ("L", tally.removeFromLeft (24.0f), juce::Justification::centredLeft);
        g.setColour (palette::ink);
        g.drawText (fmt (shiftL), tally, juce::Justification::centredLeft);

        auto tally2 = juce::Rectangle<float> (156.0f, 12.0f)
                          .withPosition (box.getRight() - 162.0f, box.getY() + 20.0f);
        g.setColour (palette::inkMid);
        g.drawText ("R", tally2.removeFromLeft (24.0f), juce::Justification::centredLeft);
        g.setColour (palette::ink);
        g.drawText (fmt (shiftR), tally2, juce::Justification::centredLeft);
    }

    // --- Cadre + legende de figure ---------------------------------------------
    g.setColour (palette::ink);
    g.drawRect (box, 1.0f);

    const juce::String cap = "FIG. 1 - SPECTRUM DISPLACEMENT, EVERY PARTIAL MOVED BY THE SAME HZ";
    g.setFont (fonts::lettering (10.0f));
    g.setColour (palette::inkMid);
    g.drawText (cap, caption.withTrimmedTop (4.0f), juce::Justification::bottomLeft);

    const float capW = juce::GlyphArrangement::getStringWidth (fonts::lettering (10.0f), cap);
    g.setColour (palette::inkFaint);
    g.drawHorizontalLine ((int) (caption.getBottom() - 3.0f),
                          caption.getX() + capW + 10.0f, caption.getRight());
}

}
