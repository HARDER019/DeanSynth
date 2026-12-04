#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "Eq.h"
#include <array>
#include <vector>

class DeanSynthAudioProcessor : public juce::AudioProcessor
{
public:
    DeanSynthAudioProcessor();
    ~DeanSynthAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "DeanSynth"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 5.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    struct Ladder
    {
        float s[4] {};
        void reset() { for (auto& x : s) x = 0.f; }
        float process (float in, float fc, float k, float sr);
    };

    struct Voice
    {
        bool active = false, gate = false;
        int note = -1;
        float vel = 0.f;
        double freq = 440.0, target = 440.0;
        double p1 = 0.0, p2 = 0.0, p3 = 0.0;
        juce::ADSR env, fenv;
        Ladder lad;
        uint32_t age = 0;
    };

    struct Params
    {
        float wave1, wave2, detune, osc2semi, sub;
        float cutoff, res, fenv, fdecay, drive;
        float attack, decay, sustain, release;
        float glide;
        int   lfoShape, lfo2Shape;
        float lfoRate, vibrato, lfoCut, lfoAmp, lfoWave;
        float lfo2Rate, lfo2Pitch, lfo2Cut, lfo2Amp, lfo2Wave;
        float eqLowFreq, eqLowGain, eqMidFreq, eqMidGain, eqMidQ, eqHighFreq, eqHighGain;
        float chorus, delayTime, delayMix, reverb, revSize, master;
        bool mono;
    } p {};

    void readParams();
    void handleMidi (const juce::MidiMessage&);
    void noteOn (int note, float vel);
    void noteOff (int note);
    void startVoice (Voice&);
    void releaseVoice (Voice&);
    void render (float* L, float* R, int start, int num);

    std::array<Voice, 8> voices;
    std::vector<int> noteStack;
    double lastFreq = 0.0, sr = 44100.0, lfoPhase = 0.0, lfo2Phase = 0.0;
    float lfoHeld1 = 0.f, lfoHeld2 = 0.f;
    uint32_t rngState = 12345u;
    Biquad eq[3][2];
    uint32_t counter = 0;

    std::vector<float> delayL, delayR;
    int writePos = 0;

    juce::dsp::Chorus<float> chorus;
    juce::Reverb reverb;
    int currentProgram = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DeanSynthAudioProcessor)
};
