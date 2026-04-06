/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
AudioslaveAudioProcessorEditor::AudioslaveAudioProcessorEditor (AudioslaveAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setSize (600, 300);
    startTimerHz(60);
}

AudioslaveAudioProcessorEditor::~AudioslaveAudioProcessorEditor()
{
}

//==============================================================================
void AudioslaveAudioProcessorEditor::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds();
    auto topArea = bounds.removeFromTop(getHeight() / 2);
    auto bottomArea = bounds;

    //note display
    g.setColour(juce::Colours::white);
    g.setFont(25.0f);
    g.drawFittedText("Note:", topArea.removeFromTop(30), juce::Justification::centred, 1);

    g.setFont(40.0f);
    g.setColour(audioProcessor.centDifference == 0 ? juce::Colours::green : juce::Colours::white);
    g.drawFittedText(audioProcessor.closestNoteName, topArea.removeFromTop(50), juce::Justification::centred, 1);
    g.setColour(juce::Colours::white);

    g.setFont(20.0f); 
    g.drawFittedText((audioProcessor.centDifference == 0 ? "+" + juce::String(audioProcessor.centDifference) : juce::String(audioProcessor.centDifference)), topArea, juce::Justification::centred, 1);

    //graph

	if (!audioProcessor.isFftReady())
	{
		return;
	}

    float* fftData = audioProcessor.getFftDataPointer();
    int width = bottomArea.getWidth();
    int height = bottomArea.getHeight();
    std::vector<float> magnitudes(width, 0.0f);
    for (int i = 0; i < width; i++)
    {
		int fftIndex = juce::jlimit(0, audioProcessor.fftSize / 2 - 1, i * (audioProcessor.fftSize/2) / width);
        float level = fftData[fftIndex];
		magnitudes[i] = juce::jmap(juce::Decibels::gainToDecibels(level, -100.0f), -100.0f, 0.0f, 0.0f, 1.0f);
    }

	g.setColour(juce::Colours::white);
    for (int i = 1; i < width; ++i)
    {
        float x1 = i - 1;
        float y1 = bottomArea.getBottom() - magnitudes[i - 1] * height;
        float x2 = i;
        float y2 = bottomArea.getBottom() - magnitudes[i] * height;
        g.drawLine(x1, y1, x2, y2);
    }

	audioProcessor.setFftConsumed();
}


void AudioslaveAudioProcessorEditor::resized()
{
    // This is generally where you'll want to lay out the positions of any
    // subcomponents in your editor..
}

void AudioslaveAudioProcessorEditor::timerCallback()
{
    if (audioProcessor.isFftReady())
        repaint();
}

