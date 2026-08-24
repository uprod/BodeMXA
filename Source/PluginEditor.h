#pragma once

/*  BodeMXA — feuille "Service Manual" de la famille MXA.
    Encre spot ultraviolet. FIG. 1 = le spectre deplace en bloc (serie de
    reference et serie decalee du meme nombre de hertz, meme arithmetique
    que le moteur) ; FIG. 2 = le modulateur a bande laterale unique
    (Hilbert, quadrature cos/sin, boucle de feedback) ; quatre commandes
    (SHIFT, STEREO, FEEDBACK, MIX).
    Le gabarit de la feuille (cadre, cartouche, figures, cadrans) suit
    ../PhaserMXA/DESIGN.md, l'autorite de design de la famille.
*/

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "ManualStyle.h"
#include "SpectrumPlot.h"
#include "SchematicDiagram.h"

namespace bodemxa
{

class BodeEditor : public juce::AudioProcessorEditor,
                   private juce::Timer
{
public:
    explicit BodeEditor (BodeProcessor& proc);
    ~BodeEditor() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    using APVTS   = juce::AudioProcessorValueTreeState;
    using SAttach = APVTS::SliderAttachment;

    struct Dial
    {
        juce::Slider slider;
        juce::Label  name;
        std::unique_ptr<SAttach> attachment;
    };

    void setupDial (Dial& d, const juce::String& labelText, const juce::String& paramID);
    void timerCallback() override;

    void drawSheetFrame (juce::Graphics& g);
    void drawHeader (juce::Graphics& g);

    BodeProcessor& bodeProcessor;

    ManualLookAndFeel lookAndFeel;
    juce::Image       filmTexture;

    SpectrumPlot     plot;
    SchematicDiagram schematic;

    Dial shiftDial, stereoDial, feedbackDial, mixDial;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BodeEditor)
};

}
