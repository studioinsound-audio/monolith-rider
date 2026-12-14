#include "../PluginEditor.h"
#include "../PluginProcessor.h"

namespace obelisk::rider
{
juce::AudioProcessorEditor* MonolithRiderAudioProcessor::createEditor()
{
    return new MonolithRiderAudioProcessorEditor(*this);
}
} // namespace obelisk::rider

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new obelisk::rider::MonolithRiderAudioProcessor();
}
