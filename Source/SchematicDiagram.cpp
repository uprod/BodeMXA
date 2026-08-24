#include "SchematicDiagram.h"
#include "ManualStyle.h"
#include "BodeEngine.h"

namespace bodemxa
{

namespace
{
    // Epaisseur de trait proportionnelle a une quantite 0..1 : la geometrie
    // porte la valeur, jamais la couleur seule.
    float weightFor (float amount01)
    {
        return 0.7f + 2.4f * juce::jlimit (0.0f, 1.0f, amount01);
    }

    void drawArrowHead (juce::Graphics& g, juce::Point<float> tip, juce::Point<float> dir, float size)
    {
        dir = dir / (dir.getDistanceFromOrigin() + 1.0e-6f);
        const juce::Point<float> n (-dir.y, dir.x);
        juce::Path p;
        p.addTriangle (tip, tip - dir * size + n * (size * 0.55f),
                             tip - dir * size - n * (size * 0.55f));
        g.fillPath (p);
    }

    void drawDashedLine (juce::Graphics& g, juce::Line<float> line, float thickness)
    {
        const float dashes[] = { 3.0f, 3.0f };
        g.drawDashedLine (line, dashes, 2, thickness);
    }

    void drawSummingNode (juce::Graphics& g, juce::Point<float> c, float r)
    {
        g.setColour (palette::film);
        g.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);
        g.setColour (palette::ink);
        g.drawEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f, 1.1f);
        g.drawLine (c.x - r * 0.5f, c.y, c.x + r * 0.5f, c.y, 1.0f);
        g.drawLine (c.x, c.y - r * 0.5f, c.x, c.y + r * 0.5f, 1.0f);
    }

    // Multiplieur : croix en X dans un cercle (modulateur du schema).
    void drawMultiplier (juce::Graphics& g, juce::Point<float> c, float r)
    {
        g.setColour (palette::film);
        g.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);
        g.setColour (palette::ink);
        g.drawEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f, 1.1f);
        const float d = r * 0.42f;
        g.drawLine (c.x - d, c.y - d, c.x + d, c.y + d, 1.0f);
        g.drawLine (c.x - d, c.y + d, c.x + d, c.y - d, 1.0f);
    }
}

SchematicDiagram::SchematicDiagram (BodeProcessor& proc)
    : processor (proc)
{
    auto& apvts = processor.getAPVTS();
    shift    = apvts.getRawParameterValue ("shift");
    feedback = apvts.getRawParameterValue ("feedback");
    mix      = apvts.getRawParameterValue ("mix");

    setInterceptsMouseClicks (false, false);
}

void SchematicDiagram::paint (juce::Graphics& g)
{
    const float w = (float) getWidth();
    auto caption  = getLocalBounds().toFloat().removeFromBottom (16.0f);

    const float shiftV = shift->load();
    const float fbV    = feedback->load();
    const float mixV   = mix->load();
    const float phase  = processor.getUiPhase01();

    // Rangs horizontaux du schema.
    const float fbY  = 8.0f;     // boucle de feedback
    const float iY   = 30.0f;    // chemin I (0 degres)
    const float qY   = 52.0f;    // chemin Q (90 degres)
    const float oscY = 72.0f;    // centre du cercle oscillateur
    const float dryY = 78.0f;    // rail dry

    // Colonnes.
    const float inX     = 12.0f;
    const float branchX = 34.0f;
    const float sumFbX  = 62.0f;
    const float hilX    = w * 0.16f;
    const float hilW    = 70.0f;
    const float multX   = w * 0.46f;
    const float sumX    = w * 0.60f;
    const float mixX    = w * 0.86f;
    const float outX    = w - 16.0f;

    const juce::Rectangle<float> hil (hilX, iY - 8.0f, hilW, qY - iY + 16.0f);

    const float wetW = weightFor (mixV);
    const float dryW = weightFor (1.0f - mixV);

    // --- Rail d'entree et derivation dry ------------------------------------
    g.setColour (palette::ink);
    g.drawEllipse (inX - 3.0f, iY - 3.0f, 6.0f, 6.0f, 1.1f);                  // borne IN
    g.drawLine (inX + 3.0f, iY, sumFbX - 8.0f, iY, 1.2f);
    g.fillEllipse (branchX - 2.2f, iY - 2.2f, 4.4f, 4.4f);                    // noeud de derivation

    g.setColour (palette::ink.withAlpha (0.9f));
    g.drawLine (branchX, iY, branchX, dryY, dryW * 0.75f + 0.4f);             // descente dry
    g.drawLine (branchX, dryY, mixX, dryY, dryW);                             // rail dry
    g.drawLine (mixX, dryY, mixX, oscY - 6.0f, dryW);                         // remontee vers le mix

    g.setFont (fonts::lettering (9.0f));
    g.setColour (palette::inkMid);
    g.drawText ("IN", juce::Rectangle<float> (24.0f, 10.0f).withPosition (inX - 8.0f, iY - 17.0f),
                juce::Justification::centredLeft);
    g.drawText ("DRY", juce::Rectangle<float> (30.0f, 10.0f).withPosition (branchX + 8.0f, dryY - 13.0f),
                juce::Justification::centredLeft);

    // --- Sommateur d'entree (le feedback y revient) ----------------------------
    g.setColour (palette::ink);
    g.drawLine (sumFbX + 7.0f, iY, hil.getX(), iY, 1.2f);
    drawArrowHead (g, { hil.getX(), iY }, { 1.0f, 0.0f }, 6.0f);
    drawSummingNode (g, { sumFbX, iY }, 7.0f);

    // --- HILBERT : les deux chemins a 90 degres --------------------------------
    g.setColour (palette::film);
    g.fillRect (hil);
    g.setColour (palette::ink);
    g.drawRect (hil, 1.2f);
    g.setFont (fonts::lettering (10.0f));
    g.drawText ("HILBERT", hil.withHeight (13.0f), juce::Justification::centred);
    {
        // Glyphe : deux petites sinusoides decalees d'un quart de periode.
        g.setColour (palette::inkMid);
        for (int path = 0; path < 2; ++path)
        {
            juce::Path p;
            auto r = hil.reduced (10.0f, 3.0f).withTrimmedTop (12.0f);
            const float y0 = r.getY() + (path == 0 ? r.getHeight() * 0.30f : r.getHeight() * 0.75f);
            for (int s = 0; s <= 20; ++s)
            {
                const float t = (float) s / 20.0f;
                const float px = r.getX() + t * r.getWidth();
                const float py = y0 - 3.0f * std::sin (juce::MathConstants<float>::twoPi * t
                                                       + (path == 0 ? 0.0f : juce::MathConstants<float>::halfPi));
                if (s == 0) p.startNewSubPath (px, py);
                else        p.lineTo (px, py);
            }
            g.strokePath (p, juce::PathStrokeType (0.9f));
        }
    }

    // --- Les deux sorties I / Q vers les multiplieurs ---------------------------
    g.setColour (palette::ink);
    g.drawLine (hil.getRight(), iY, multX - 8.0f, iY, 1.2f);
    g.drawLine (hil.getRight(), qY, multX - 8.0f, qY, 1.2f);
    g.setFont (fonts::lettering (9.0f));
    g.setColour (palette::inkMid);
    g.drawText ("I 0", juce::Rectangle<float> (36.0f, 10.0f).withPosition (hil.getRight() + 6.0f, iY - 13.0f),
                juce::Justification::centredLeft);
    g.drawText ("Q 90", juce::Rectangle<float> (44.0f, 10.0f).withPosition (hil.getRight() + 6.0f, qY - 13.0f),
                juce::Justification::centredLeft);

    drawMultiplier (g, { multX, iY }, 8.0f);
    drawMultiplier (g, { multX, qY }, 8.0f);

    // --- L'oscillateur en quadrature : cos vers I, sin vers Q ------------------
    {
        const float r  = 11.0f;
        const float cx = multX - 34.0f;

        g.setColour (palette::spot.withAlpha (0.6f));
        drawDashedLine (g, { { cx + r * 0.7f, oscY - r * 0.7f }, { multX - 6.0f, iY + 6.0f } }, 1.0f);
        drawDashedLine (g, { { cx + r, oscY }, { multX - 8.0f, qY } }, 1.0f);

        g.setColour (palette::film);
        g.fillEllipse (cx - r, oscY - r, r * 2.0f, r * 2.0f);
        g.setColour (palette::ink);
        g.drawEllipse (cx - r, oscY - r, r * 2.0f, r * 2.0f, 1.1f);

        // Un cycle de sinus dans le cercle ; le point est la phase reelle.
        juce::Path sine;
        for (int i = 0; i <= 24; ++i)
        {
            const float t = (float) i / 24.0f;
            const float sx = cx - 6.5f + 13.0f * t;
            const float sy = oscY - 4.5f * std::sin (t * juce::MathConstants<float>::twoPi);
            if (i == 0) sine.startNewSubPath (sx, sy);
            else        sine.lineTo (sx, sy);
        }
        g.setColour (palette::inkMid);
        g.strokePath (sine, juce::PathStrokeType (1.0f));

        const float dx = cx - 6.5f + 13.0f * juce::jlimit (0.0f, 1.0f, phase);
        const float dy = oscY - 4.5f * std::sin (juce::jlimit (0.0f, 1.0f, phase)
                                                 * juce::MathConstants<float>::twoPi);
        g.setColour (palette::spot);
        g.fillEllipse (dx - 2.2f, dy - 2.2f, 4.4f, 4.4f);

        g.setFont (fonts::lettering (9.0f));
        g.setColour (palette::inkMid);
        g.drawText ("OSC", juce::Rectangle<float> (30.0f, 10.0f).withPosition (cx - r - 36.0f, oscY - 5.0f),
                    juce::Justification::centredRight);
        g.drawText ("cos", juce::Rectangle<float> (28.0f, 10.0f).withPosition (multX - 30.0f, iY - 24.0f),
                    juce::Justification::centredLeft);
        g.drawText ("sin", juce::Rectangle<float> (28.0f, 10.0f).withPosition (multX + 12.0f, qY + 8.0f),
                    juce::Justification::centredLeft);

        // Le decalage reellement applique, en machine a ecrire, sur
        // cartouche film a droite du cercle (sous les amorces cos/sin).
        const juce::String sign = shiftV > 0.049f ? "+" : "";
        const juce::String freqText = std::abs (shiftV) >= 1000.0f
            ? sign + juce::String (shiftV / 1000.0f, 2) + " kHz"
            : sign + juce::String (shiftV, 1) + " Hz";
        auto tally = juce::Rectangle<float> (74.0f, 11.0f).withPosition (cx + r + 10.0f, oscY - 1.0f);
        g.setColour (palette::film);
        g.fillRect (tally);
        g.setFont (fonts::mono (9.0f));
        g.setColour (palette::ink);
        g.drawText (freqText, tally, juce::Justification::centredLeft);
    }

    // --- Sommateur de bande laterale : I*cos - Q*sin ----------------------------
    g.setColour (palette::ink);
    g.drawLine (multX + 8.0f, iY, sumX, iY, 1.2f);
    g.drawLine (multX + 8.0f, qY, sumX, qY, 1.2f);
    g.drawLine (sumX, qY, sumX, iY + 7.0f, 1.2f);
    drawSummingNode (g, { sumX, iY }, 7.0f);
    g.setFont (fonts::mono (8.0f));
    g.setColour (palette::inkMid);
    g.drawText ("-", juce::Rectangle<float> (10.0f, 10.0f).withPosition (sumX + 6.0f, qY - 16.0f),
                juce::Justification::centred);

    // --- Boucle de feedback : l'epaisseur EST le feedback -----------------------
    {
        const float fbW = weightFor (fbV / 0.9f);
        const float tapX = sumX + 24.0f;
        g.setColour (palette::ink);
        g.fillEllipse (tapX - 2.2f, iY - 2.2f, 4.4f, 4.4f);
        if (fbV < 0.005f)
        {
            drawDashedLine (g, { { tapX, iY }, { tapX, fbY } }, 0.7f);
            drawDashedLine (g, { { tapX, fbY }, { sumFbX, fbY } }, 0.7f);
            drawDashedLine (g, { { sumFbX, fbY }, { sumFbX, iY - 7.0f } }, 0.7f);
        }
        else
        {
            g.drawLine (tapX, iY, tapX, fbY, fbW);
            g.drawLine (tapX, fbY, sumFbX, fbY, fbW);
            g.drawLine (sumFbX, fbY, sumFbX, iY - 7.0f, fbW);
        }
        drawArrowHead (g, { sumFbX, iY - 7.0f }, { 0.0f, 1.0f }, 6.0f);

        // L'etiquette interrompt le trait de la boucle, comme sur un plan.
        const float tw = juce::GlyphArrangement::getStringWidth (fonts::lettering (9.0f), "FEEDBACK RETURN");
        auto area = juce::Rectangle<float> (130.0f, 10.0f).withCentre ({ (sumFbX + tapX) * 0.5f, fbY });
        g.setColour (palette::film);
        g.fillRect (area.withSizeKeepingCentre (tw + 10.0f, 10.0f));
        g.setFont (fonts::lettering (9.0f));
        g.setColour (palette::inkMid);
        g.drawText ("FEEDBACK RETURN", area, juce::Justification::centred);
    }

    // --- Rail wet vers le sommateur de mix ----------------------------------
    g.setColour (palette::ink.withAlpha (0.9f));
    g.drawLine (sumX + 24.0f, iY, mixX, iY, wetW);
    g.drawLine (mixX, iY, mixX, oscY - 6.0f - 14.0f, wetW);
    g.setFont (fonts::lettering (9.0f));
    g.setColour (palette::inkMid);
    g.drawText ("WET", juce::Rectangle<float> (30.0f, 10.0f).withPosition (mixX - 44.0f, iY - 13.0f),
                juce::Justification::centredRight);

    const float mixY = oscY - 6.0f - 6.0f;
    drawSummingNode (g, { mixX, mixY }, 8.0f);
    g.drawText ("MIX", juce::Rectangle<float> (30.0f, 10.0f).withPosition (mixX + 12.0f, mixY - 20.0f),
                juce::Justification::centredLeft);

    // --- Sortie --------------------------------------------------------------
    g.setColour (palette::ink);
    g.drawLine (mixX + 8.0f, mixY, outX - 3.0f, mixY, 1.4f);
    g.fillEllipse (outX - 3.0f, mixY - 3.0f, 6.0f, 6.0f);                     // borne OUT
    g.setColour (palette::inkMid);
    g.drawText ("OUT", juce::Rectangle<float> (28.0f, 10.0f).withPosition (outX - 24.0f, mixY - 17.0f),
                juce::Justification::centredRight);

    // --- Legende de figure ----------------------------------------------------
    const juce::String cap = "FIG. 2 - SIGNAL PATH, SINGLE-SIDEBAND MODULATOR";
    g.setFont (fonts::lettering (10.0f));
    g.setColour (palette::inkMid);
    g.drawText (cap, caption.withTrimmedTop (4.0f), juce::Justification::bottomLeft);

    const float capW = juce::GlyphArrangement::getStringWidth (fonts::lettering (10.0f), cap);
    g.setColour (palette::inkFaint);
    g.drawHorizontalLine ((int) (caption.getBottom() - 3.0f),
                          caption.getX() + capW + 10.0f, caption.getRight());
}

}
