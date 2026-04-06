/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <string>

//==============================================================================
AudioslaveAudioProcessor::AudioslaveAudioProcessor() : AudioProcessor(BusesProperties()
#if ! JucePlugin_IsMidiEffect
#if ! JucePlugin_IsSynth
    .withInput("Input", juce::AudioChannelSet::mono(), true)
#endif
    .withOutput("Output", juce::AudioChannelSet::mono(), true)
#endif
) ,forwardFFT(fftOrder), window(fftSize, juce::dsp::WindowingFunction<float>::hann)
{
}

AudioslaveAudioProcessor::~AudioslaveAudioProcessor()
{
}

//==============================================================================
const juce::String AudioslaveAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool AudioslaveAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool AudioslaveAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool AudioslaveAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double AudioslaveAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int AudioslaveAudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
}

int AudioslaveAudioProcessor::getCurrentProgram()
{
    return 0;
}

void AudioslaveAudioProcessor::setCurrentProgram (int index)
{
}

const juce::String AudioslaveAudioProcessor::getProgramName (int index)
{
    return {};
}

void AudioslaveAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
}

//==============================================================================


void AudioslaveAudioProcessor::pushNextSampleIntoFifo(float sample) noexcept
{
    if (fifoIndex == fftSize)
    {
        juce::zeromem(fftData, sizeof(fftData));
        memcpy(fftData, fifo, sizeof(fifo));
        window.multiplyWithWindowingTable(fftData, fftSize);
        forwardFFT.performFrequencyOnlyForwardTransform(fftData);
        fifoIndex = 0;
		nextFFTBlockReady = true;
    }
    fifo[fifoIndex++] = sample;
}

double AudioslaveAudioProcessor::getFundamentalFrequencyAndInterpolate(float* fftData, int fftSize, double sampleRate)
{
 
    //harmonic product sumation and getting base index frequency 
    const int maxDownsample = 6;
    const int spectrumSize = fftSize / 2;

    std::vector<float> hps(spectrumSize, 0.0f);

    for (int i = 0; i < spectrumSize; ++i)
    {
        hps[i] = fftData[i];
    }

    for (int factor = 2; factor <= maxDownsample; ++factor)
    {
        for (int i = 0; i < spectrumSize / factor; ++i)
        {
            hps[i] *= fftData[i * factor];
        }
    }

    int maxIndex = 1;
    float maxAmplitude = 0.0f;
    for (int i = 1; i < spectrumSize / maxDownsample; ++i)
    {
        if (hps[i] > maxAmplitude)
        {
            maxAmplitude = hps[i];
            maxIndex = i;
        }
    }

    //interpolate base frequency index
    float divider = (hps[maxIndex - 1] - 2.0f * hps[maxIndex] + hps[maxIndex + 1]);
    if (maxIndex <= 0 || maxIndex >= spectrumSize / maxDownsample - 1 || maxAmplitude < magnitudeThreshold || divider == 0)
    {
    	return -1;
    }
    else
    {
        float delta = 0.5f * (hps[maxIndex - 1] - hps[maxIndex + 1]) / divider;
        float interpolatedIndex = maxIndex + delta;
        float binWidth = sampleRate / (float)fftSize;
        return interpolatedIndex * binWidth;
    }
    
}

std::string AudioslaveAudioProcessor::getClosestNote(double frequency)
{
    double midiNote = 69.0 + 12.0 * std::log2(frequency / 440.0);
    int roundedNote = int(std::round(midiNote));
    std::string name = notes[roundedNote % 12];
    return name;
}

double AudioslaveAudioProcessor::getCentDifference(double frequency)
{
    double midiNote = 69.0 + 12.0 * std::log2(frequency / 440.0);
    double roundedNote = std::round(midiNote);
    double cents = (std::round((midiNote - roundedNote) * 100));
    return cents;
}

void AudioslaveAudioProcessor::prepareToPlay (double sR, int samplesPerBlock)
{
	sampleRate = sR;
    fifoIndex = 0;
    std::fill(std::begin(fifo), std::end(fifo), 0.0f);
    std::fill(std::begin(fftData), std::end(fftData), 0.0f);
}

void AudioslaveAudioProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool AudioslaveAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    // This is the place where you check if the layout is supported.
    // In this template code we only support mono or stereo.
    // Some plugin hosts, such as certain GarageBand versions, will only
    // load plugins that support stereo bus layouts.
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono())
        return false;

    // This checks if the input layout matches the output layout
   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}
#endif


void AudioslaveAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    

    const int numSamples = buffer.getNumSamples();

    const float* channelData = (numSamples > 0) ? buffer.getReadPointer(0) : nullptr;

    for (int i = 0; i < numSamples; ++i)
    {
		float sample = channelData[i] ? channelData[i] : 0.0f;
        pushNextSampleIntoFifo(sample);
    }

    double frequency = getFundamentalFrequencyAndInterpolate(fftData, fftSize, sampleRate);

    if (frequency <= 0.0)
    {
        closestNoteName = "-";
        centDifference = 0.0f;
    }
    else
    {
        closestNoteName = getClosestNote(frequency);
        centDifference = getCentDifference(frequency);
    }
    
}

//==============================================================================
bool AudioslaveAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* AudioslaveAudioProcessor::createEditor()
{
    return new AudioslaveAudioProcessorEditor (*this);
}

//==============================================================================
void AudioslaveAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // You should use this method to store your parameters in the memory block.
    // You could do that either as raw data, or use the XML or ValueTree classes
    // as intermediaries to make it easy to save and load complex data.
}

void AudioslaveAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // You should use this method to restore your parameters from this memory block,
    // whose contents will have been created by the getStateInformation() call.
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{

    return new AudioslaveAudioProcessor();
}
