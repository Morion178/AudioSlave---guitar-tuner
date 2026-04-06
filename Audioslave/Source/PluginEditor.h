/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
/**
*/
class AudioslaveAudioProcessorEditor  : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    AudioslaveAudioProcessorEditor (AudioslaveAudioProcessor&);
    ~AudioslaveAudioProcessorEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;

    enum {
        scopeSize = 512
    };
private:
    // This reference is provided as a quick way for your editor to
    // access the processor object that created it.

    void timerCallback() override;
    AudioslaveAudioProcessor& audioProcessor;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AudioslaveAudioProcessorEditor)
};
