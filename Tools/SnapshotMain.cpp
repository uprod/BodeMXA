// Outil de capture hors-ecran pour la revue de design : instancie le
// processeur et l'editeur sans peripherique audio ni fenetre, envoie un
// sinus pur de 1000 Hz a travers processBlock et MESURE la frequence de
// sortie par comptage de passages a zero : decale de +200 Hz, il doit
// ressortir a ~1200 Hz — la preuve physique que le decaleur decale, et dans
// le bon sens. Puis peint l'editeur en 2x dans un PNG.
//   usage : BodeMXASnapshot <sortie.png> [alt]
//   "alt" : valeurs non par defaut (decalage negatif, stereo, feedback)

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>

#include "../Source/PluginProcessor.h"

int main (int argc, char* argv[])
{
    if (argc < 2)
    {
        std::cerr << "usage: BodeMXASnapshot <sortie.png> [alt]\n";
        return 1;
    }

    juce::ScopedJuceInitialiser_GUI juceInit;

    bodemxa::BodeProcessor proc;

    auto set = [&proc] (const juce::String& id, float v01)
    {
        if (auto* p = proc.getAPVTS().getParameter (id))
            p->setValueNotifyingHost (v01);
    };

    auto setShiftHz = [&proc] (float hz)
    {
        if (auto* p = proc.getAPVTS().getParameter ("shift"))
            p->setValueNotifyingHost (p->getNormalisableRange().convertTo0to1 (hz));
    };

    // --- Mesure : 1000 Hz decale de +200 Hz doit sortir a ~1200 Hz -----------
    setShiftHz (200.0f);
    set ("mix", 1.0f);
    set ("feedback", 0.0f);
    set ("stereo", 0.0f);

    proc.prepareToPlay (48000.0, 512);
    juce::AudioBuffer<float> buffer (2, 512);
    juce::MidiBuffer midi;

    float phase = 0.0f, prev = 0.0f;
    int crossings = 0, measured = 0;
    for (int i = 0; i < 120; ++i)
    {
        for (int n = 0; n < buffer.getNumSamples(); ++n)
        {
            const float x = 0.5f * std::sin (phase);
            phase += 2.0f * juce::MathConstants<float>::pi * 1000.0f / 48000.0f;
            buffer.setSample (0, n, x);
            buffer.setSample (1, n, x);
        }
        proc.processBlock (buffer, midi);
        if (i >= 20)   // apres stabilisation des filtres de Hilbert
            for (int n = 0; n < buffer.getNumSamples(); ++n)
            {
                const float y = buffer.getSample (0, n);
                if (prev <= 0.0f && y > 0.0f)
                    ++crossings;
                prev = y;
                ++measured;
            }
    }
    const double freq = (double) crossings * 48000.0 / (double) measured;
    std::cout << "frequence mesuree: " << freq << " Hz (attendu ~1200)\n";
    if (freq < 1150.0 || freq > 1250.0)
    {
        std::cerr << "ERREUR: le decalage de frequence est faux\n";
        return 4;
    }

    // --- Reglages de la feuille, puis capture ----------------------------------
    if (argc > 2 && juce::String (argv[2]) == "alt")
    {
        setShiftHz (-320.0f);
        set ("stereo", 0.75f);
        set ("feedback", 0.55f);
        set ("mix", 0.70f);
    }
    else
    {
        setShiftHz (50.0f);
        set ("mix", 0.5f);
    }
    for (int i = 0; i < 20; ++i)
    {
        buffer.clear();
        proc.processBlock (buffer, midi);
    }

    std::unique_ptr<juce::AudioProcessorEditor> editor (proc.createEditor());
    if (editor == nullptr)
        return 2;

    const int w = editor->getWidth();
    const int h = editor->getHeight();

    juce::Image img (juce::Image::ARGB, w * 2, h * 2, true);
    {
        juce::Graphics g (img);
        g.addTransform (juce::AffineTransform::scale (2.0f));
        editor->paintEntireComponent (g, true);
    }

    juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]);
    out.deleteFile();
    juce::FileOutputStream os (out);
    if (! os.openedOk())
        return 3;

    juce::PNGImageFormat().writeImageToStream (img, os);
    std::cout << "ecrit: " << out.getFullPathName() << " (" << w * 2 << "x" << h * 2 << ")\n";
    return 0;
}
