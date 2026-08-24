#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace bodemxa
{

namespace IDs
{
    constexpr auto shift    = "shift";
    constexpr auto stereo   = "stereo";
    constexpr auto feedback = "feedback";
    constexpr auto mix      = "mix";
}

juce::AudioProcessorValueTreeState::ParameterLayout BodeProcessor::createLayout()
{
    using P = juce::AudioParameterFloat;

    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Affichages "tally" a la machine a ecrire, dans l'editeur comme dans
    // les lignes d'automation de l'hote.
    const auto hzAttr = juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int)
        {
            const juce::String sign = v > 0.049f ? "+" : "";
            return std::abs (v) >= 1000.0f ? sign + juce::String (v / 1000.0f, 2) + " kHz"
                                           : sign + juce::String (v, 1) + " Hz";
        })
        .withValueFromStringFunction ([] (const juce::String& t)
        {
            const float x = t.getFloatValue();
            return t.containsIgnoreCase ("k") ? x * 1000.0f : x;
        });

    const auto pctAttr = juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; })
        .withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue() / 100.0f; });

    // Skew symetrique : de la finesse autour de zero, la ou vivent les
    // spirales lentes ; +50 Hz par defaut, l'inharmonicite immediate.
    params.push_back (std::make_unique<P> (juce::ParameterID { IDs::shift, 1 },
        "Shift", juce::NormalisableRange<float> (-2000.0f, 2000.0f, 0.1f, 0.35f, true), 50.0f, hzAttr));

    params.push_back (std::make_unique<P> (juce::ParameterID { IDs::stereo, 1 },
        "Stereo", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f, pctAttr));

    params.push_back (std::make_unique<P> (juce::ParameterID { IDs::feedback, 1 },
        "Feedback", juce::NormalisableRange<float> (0.0f, 0.9f, 0.001f), 0.0f, pctAttr));

    params.push_back (std::make_unique<P> (juce::ParameterID { IDs::mix, 1 },
        "Mix", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f, pctAttr));

    return { params.begin(), params.end() };
}

BodeProcessor::BodeProcessor()
    : AudioProcessor (BusesProperties()
        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
}

BodeProcessor::~BodeProcessor() = default;

void BodeProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    pushParameterUpdatesToEngine();
    engine.prepare (sampleRate, getTotalNumOutputChannels());
    dryBuffer.setSize (getTotalNumOutputChannels(), samplesPerBlock);
}

void BodeProcessor::releaseResources()
{
    engine.reset();
}

bool BodeProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& main = layouts.getMainOutputChannelSet();
    if (main != juce::AudioChannelSet::mono() && main != juce::AudioChannelSet::stereo())
        return false;

    return layouts.getMainInputChannelSet() == main;
}

void BodeProcessor::pushParameterUpdatesToEngine()
{
    engine.setShiftHz  (apvts.getRawParameterValue (IDs::shift)->load());
    engine.setStereo   (apvts.getRawParameterValue (IDs::stereo)->load());
    engine.setFeedback (apvts.getRawParameterValue (IDs::feedback)->load());
}

void BodeProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    pushParameterUpdatesToEngine();

    // Copie du son sec : le mix resomme direct + decale a la sortie.
    dryBuffer.makeCopyOf (buffer, true);

    engine.process (buffer);   // 'buffer' = signal decale (wet)

    const float wetAmt = apvts.getRawParameterValue (IDs::mix)->load();
    const float dryAmt = 1.0f - wetAmt;

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        auto* wet = buffer.getWritePointer (ch);
        const auto* dryIn = dryBuffer.getReadPointer (juce::jmin (ch, dryBuffer.getNumChannels() - 1));

        for (int n = 0; n < buffer.getNumSamples(); ++n)
            wet[n] = dryAmt * dryIn[n] + wetAmt * wet[n];
    }
}

juce::AudioProcessorEditor* BodeProcessor::createEditor()
{
    return new BodeEditor (*this);
}

void BodeProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void BodeProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

}

// Point d'entree du plugin JUCE — doit etre au niveau global.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new bodemxa::BodeProcessor();
}
