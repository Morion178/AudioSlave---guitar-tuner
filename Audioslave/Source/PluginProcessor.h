/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <string>

//==============================================================================
/**
*/
class AudioslaveAudioProcessor  : public juce::AudioProcessor
{
public:
    //==============================================================================
    AudioslaveAudioProcessor();
    ~AudioslaveAudioProcessor() override;
   
    //==============================================================================
    void pushNextSampleIntoFifo(float sample) noexcept;
    double getFundamentalFrequencyAndInterpolate(float* fftData, int fftSize, double sampleRate);
    std::string getClosestNote(double frequency);
    double getCentDifference(double frequency);

    float* getFftDataPointer() { return fftData;}
	bool isFftReady() { return nextFFTBlockReady;}
	void setFftConsumed() { nextFFTBlockReady = false; }

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void timerCallback();
    //void getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill) override;

    bool supportsDoublePrecisionProcessing() const override { return false; }

	//==============================================================================

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    std::string closestNoteName = "C";
    double centDifference = 0;

    enum {
        fftOrder = 12,
        fftSize = 1 << fftOrder,
        scopeSize = 512
    };
private:
    double sampleRate = 44100.0;
    juce::dsp::FFT forwardFFT;
    juce::dsp::WindowingFunction<float> window;
    float fifo[fftSize];
    float fftData[2 * fftSize];
    int fifoIndex = 0;
    bool nextFFTBlockReady = false;
    float scopeData[scopeSize];
    float magnitudeThreshold = 1.0f;
    double smoothedFrequency = -1.0;
    
    std::vector<std::string> notes = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    
    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AudioslaveAudioProcessor)
        
};
