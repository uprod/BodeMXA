#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <atomic>

namespace bodemxa
{

// Moteur de decalage de frequence (frequency shifter, d'apres Harald Bode) :
// toutes les frequences sont deplacees du MEME nombre de hertz — pas en
// demi-tons. Les rapports harmoniques se brisent : timbre cloche, metal,
// spirales sans fin aux petits decalages.
//
// Concept DSP - bande laterale unique : on fabrique deux copies du signal
// dephasees de 90 degres (paire de Hilbert, deux chaines de passe-tout),
// puis on les multiplie par un oscillateur en quadrature (cos et sin) :
//   y = I*cos(2*pi*f*t) - Q*sin(2*pi*f*t)
// Le spectre entier glisse de f hertz — vers le haut ou le bas selon le
// signe. Un decalage negatif qui traverse zero se replie (|f|), comme sur
// les Bode d'origine.
class BodeEngine
{
public:
    void prepare (double sampleRate, int numChannels);
    void reset();

    // Parametres (mis a jour a chaque bloc par le processeur).
    void setShiftHz (float hz)   noexcept { shiftHz = hz; }
    void setStereo  (float s01)  noexcept { stereo = s01; }
    void setFeedback (float f01) noexcept { feedback = f01; }

    // Remplace le contenu de 'buffer' par le signal decale (wet seul).
    void process (juce::AudioBuffer<float>& buffer);

    // Verites d'affichage pour l'editeur (FIG. 2, ~30 Hz).
    float getUiPhase01() const noexcept { return uiPhase01.load(); }

    // Decalage reellement applique a chaque canal : la droite tourne en
    // sens inverse quand STEREO monte. Partage avec FIG. 1.
    static float shiftForChannel (int ch, float shift, float stereo01) noexcept
    {
        return ch == 0 ? shift : shift * (1.0f - 2.0f * stereo01);
    }

private:
    // Section passe-tout d'ordre 2 : y[n] = a2*(x[n] + y[n-2]) - x[n-2].
    struct Allpass2
    {
        float a2 = 0.0f, x1 = 0.0f, x2 = 0.0f, y1 = 0.0f, y2 = 0.0f;
        float process (float x) noexcept
        {
            const float y = a2 * (x + y2) - x2;
            x2 = x1; x1 = x;
            y2 = y1; y1 = y;
            return y;
        }
        void reset() noexcept { x1 = x2 = y1 = y2 = 0.0f; }
    };

    static constexpr int kSections = 4;

    struct Channel
    {
        Allpass2 pathI[kSections];   // chemin en phase (retarde d'un echantillon)
        Allpass2 pathQ[kSections];   // chemin en quadrature (+90 degres)
        float    delayedI = 0.0f;
        double   phase = 0.0;        // phase de l'oscillateur (tours, 0..1)
        float    prevWet = 0.0f;     // pour la boucle de feedback
    };

    double fs = 48000.0;
    Channel channels[2];

    float shiftHz  = 50.0f;
    float stereo   = 0.0f;
    float feedback = 0.0f;

    std::atomic<float> uiPhase01 { 0.0f };
};

}
