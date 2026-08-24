#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

namespace bodemxa
{

// FIG. 1 - Le spectre deplace en bloc : la serie harmonique d'une reference
// de 220 Hz (tiges encre) et la meme serie apres decalage (tiges spot), sur
// un axe logarithmique — ou l'on VOIT que chaque partiel bouge du meme
// nombre de hertz, donc d'un intervalle musical different : les rapports se
// brisent, c'est toute la difference avec un pitch-shifter. Les partiels
// pousses sous zero se replient (|f|), comme sur les Bode d'origine.
// Meme arithmetique que le moteur : f' = k*f0 + SHIFT du canal gauche.
class SpectrumPlot : public juce::Component
{
public:
    explicit SpectrumPlot (BodeProcessor&);

    void paint (juce::Graphics&) override;

private:
    BodeProcessor& processor;

    std::atomic<float>* shift  = nullptr;
    std::atomic<float>* stereo = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpectrumPlot)
};

}
