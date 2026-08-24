#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

namespace bodemxa
{

// FIG. 2 - Le chemin du signal dessine comme le schema d'un manuel :
// IN -> sommateur (retour de feedback) -> HILBERT (les deux chemins 0 et
// 90 degres) -> deux multiplieurs croises avec l'oscillateur en quadrature
// (cos / sin) -> sommateur de bande laterale -> rail wet vers le mix.
// Le point spot sur le cercle OSC est la phase reelle du moteur.
class SchematicDiagram : public juce::Component
{
public:
    explicit SchematicDiagram (BodeProcessor&);

    void paint (juce::Graphics&) override;

private:
    BodeProcessor& processor;

    std::atomic<float>* shift    = nullptr;
    std::atomic<float>* feedback = nullptr;
    std::atomic<float>* mix      = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SchematicDiagram)
};

}
