#include "BodeEngine.h"

namespace bodemxa
{

namespace
{
    // Paire de Hilbert IIR (reseau a difference de phase, design classique
    // d'Olli Niemitalo) : deux chaines de 4 passe-tout dont les sorties sont
    // a ~90 degres l'une de l'autre sur toute la bande audio. Le chemin I
    // recoit en plus un retard d'un echantillon.
    constexpr float kCoeffsI[4] = { 0.4021921162426f, 0.8561710882420f,
                                    0.9722909545651f, 0.9952884791278f };
    constexpr float kCoeffsQ[4] = { 0.6923877778065f, 0.9360654322959f,
                                    0.9882295226860f, 0.9987488452737f };
}

void BodeEngine::prepare (double sampleRate, int numChannels)
{
    juce::ignoreUnused (numChannels);
    fs = sampleRate;

    for (auto& c : channels)
        for (int i = 0; i < kSections; ++i)
        {
            c.pathI[i].a2 = kCoeffsI[i] * kCoeffsI[i];
            c.pathQ[i].a2 = kCoeffsQ[i] * kCoeffsQ[i];
        }

    reset();
}

void BodeEngine::reset()
{
    for (auto& c : channels)
    {
        for (auto& s : c.pathI) s.reset();
        for (auto& s : c.pathQ) s.reset();
        c.delayedI = 0.0f;
        c.phase = 0.0;
        c.prevWet = 0.0f;
    }
    uiPhase01.store (0.0f);
}

void BodeEngine::process (juce::AudioBuffer<float>& buffer)
{
    const int numCh = juce::jmin (buffer.getNumChannels(), 2);
    const int numSm = buffer.getNumSamples();

    for (int ch = 0; ch < numCh; ++ch)
    {
        auto& c  = channels[(size_t) ch];
        auto* io = buffer.getWritePointer (ch);

        const float fShift = shiftForChannel (ch, shiftHz, stereo);
        const double inc   = (double) fShift / fs;   // tours par echantillon (signe)

        for (int n = 0; n < numSm; ++n)
        {
            // Boucle de feedback : le decale repart dans le decaleur
            // (spirales sans fin) ; tanh = garde-fou d'emballement.
            float x = io[n] + feedback * std::tanh (c.prevWet);

            // Les deux chemins de la paire de Hilbert.
            float i = x, q = x;
            for (int s = 0; s < kSections; ++s)
            {
                i = c.pathI[s].process (i);
                q = c.pathQ[s].process (q);
            }
            const float iDel = c.delayedI;   // retard d'un echantillon du chemin I
            c.delayedI = i;

            // Bande laterale unique : le signe de la phase choisit le sens.
            const float w = juce::MathConstants<float>::twoPi * (float) c.phase;
            const float y = iDel * std::cos (w) - q * std::sin (w);

            c.phase += inc;
            c.phase -= std::floor (c.phase);

            c.prevWet = y;
            io[n] = y;
        }
    }

    uiPhase01.store ((float) channels[0].phase);
}

}
