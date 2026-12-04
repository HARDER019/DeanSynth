#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <algorithm>

using namespace juce;

namespace
{
constexpr float twoPi = MathConstants<float>::twoPi;

float polyBlep (double t, double dt)
{
    if (t < dt)      { t /= dt;           return float (t + t - t * t - 1.0); }
    if (t > 1.0 - dt){ t = (t - 1.0) / dt; return float (t * t + t + t + 1.0); }
    return 0.f;
}

// shape 0 = saw, 1 = square
float osc (double& ph, double dt, float shape)
{
    const float saw = float (2.0 * ph - 1.0) - polyBlep (ph, dt);
    const float pulse = (ph < 0.5 ? 1.f : -1.f) + polyBlep (ph, dt)
                        - polyBlep (std::fmod (ph + 0.5, 1.0), dt);
    ph += dt;
    if (ph >= 1.0) ph -= 1.0;
    return saw + (pulse - saw) * shape;
}

struct PresetDef
{
    const char* name;
    std::vector<std::pair<const char*, float>> values;
};

// Presets inspired by the big, gritty, gliding analog-lead / lush-pad / heavy-bass
// sound world of modern hip-hop synth production. Anything not listed = default.
const std::vector<PresetDef>& presets()
{
    static const std::vector<PresetDef> p = {
        { "Init", {} },

        { "Scream Lead", {
            {"wave1",0.f},{"wave2",0.3f},{"detune",14.f},{"sub",0.2f},
            {"cutoff",3200.f},{"res",0.45f},{"fenv",0.35f},{"fdecay",0.6f},{"drive",0.7f},
            {"attack",0.005f},{"decay",0.5f},{"sustain",0.85f},{"release",0.5f},
            {"glide",0.12f},{"mono",1.f},{"lfoRate",5.5f},{"vibrato",0.1f},
            {"chorus",0.25f},{"delayTime",0.375f},{"delayMix",0.3f},{"reverb",0.35f},{"revSize",0.8f} } },

        { "Cosmic Glide", {
            {"wave1",0.f},{"wave2",0.5f},{"detune",18.f},{"sub",0.15f},
            {"cutoff",1800.f},{"res",0.35f},{"fenv",0.3f},{"fdecay",1.0f},{"drive",0.45f},
            {"attack",0.02f},{"decay",0.8f},{"sustain",0.8f},{"release",1.2f},
            {"glide",0.35f},{"mono",1.f},{"lfoRate",4.8f},{"vibrato",0.15f},
            {"chorus",0.4f},{"delayTime",0.45f},{"delayMix",0.35f},{"reverb",0.5f},{"revSize",0.9f} } },

        { "Texas Sunrise Pad", {
            {"wave1",0.2f},{"wave2",0.2f},{"detune",22.f},{"sub",0.2f},
            {"cutoff",1400.f},{"res",0.15f},{"fenv",0.2f},{"fdecay",2.f},{"drive",0.15f},
            {"attack",1.2f},{"decay",1.5f},{"sustain",0.8f},{"release",3.f},
            {"lfoRate",0.3f},{"lfoCut",0.3f},
            {"chorus",0.7f},{"delayMix",0.15f},{"reverb",0.8f},{"revSize",0.95f} } },

        { "Dark Reese Bass", {
            {"wave1",0.f},{"wave2",0.f},{"detune",18.f},{"sub",0.6f},
            {"cutoff",450.f},{"res",0.2f},{"fenv",0.25f},{"fdecay",0.3f},{"drive",0.6f},
            {"attack",0.003f},{"decay",0.4f},{"sustain",0.9f},{"release",0.2f},
            {"glide",0.06f},{"mono",1.f},{"chorus",0.1f},{"delayMix",0.f},{"reverb",0.05f} } },

        { "Wide Brass Stab", {
            {"wave1",0.f},{"wave2",0.f},{"detune",10.f},{"sub",0.1f},
            {"cutoff",900.f},{"res",0.2f},{"fenv",0.6f},{"fdecay",0.35f},{"drive",0.35f},
            {"attack",0.04f},{"decay",0.4f},{"sustain",0.5f},{"release",0.3f},
            {"chorus",0.4f},{"delayMix",0.15f},{"reverb",0.3f},{"revSize",0.7f} } },

        { "Analog Pluck", {
            {"wave1",0.4f},{"wave2",0.2f},{"detune",8.f},{"sub",0.2f},
            {"cutoff",1200.f},{"res",0.3f},{"fenv",0.7f},{"fdecay",0.25f},{"drive",0.3f},
            {"attack",0.001f},{"decay",0.35f},{"sustain",0.f},{"release",0.4f},
            {"chorus",0.3f},{"delayTime",0.375f},{"delayMix",0.35f},{"reverb",0.35f} } },

        { "Choir Of Ghosts", {
            {"wave1",0.6f},{"wave2",0.6f},{"detune",9.f},{"sub",0.f},
            {"cutoff",900.f},{"res",0.5f},{"fenv",0.1f},{"fdecay",2.f},{"drive",0.1f},
            {"attack",1.8f},{"decay",2.f},{"sustain",0.9f},{"release",4.f},
            {"lfoRate",0.2f},{"lfoCut",0.5f},
            {"chorus",0.6f},{"delayTime",0.5f},{"delayMix",0.25f},{"reverb",0.9f},{"revSize",0.98f} } },

        { "Acid Wobble Lead", {
            {"wave1",0.f},{"wave2",0.f},{"detune",10.f},{"sub",0.1f},
            {"cutoff",900.f},{"res",0.65f},{"fenv",0.3f},{"fdecay",0.5f},{"drive",0.6f},
            {"attack",0.005f},{"decay",0.5f},{"sustain",0.8f},{"release",0.4f},
            {"glide",0.08f},{"mono",1.f},{"lfoRate",6.f},{"lfoCut",0.7f},
            {"chorus",0.2f},{"delayMix",0.3f},{"reverb",0.3f} } },
    };
    return p;
}
} // namespace

//==============================================================================
float DeanSynthAudioProcessor::Ladder::process (float in, float fc, float k, float sr)
{
    fc = jlimit (20.f, sr * 0.45f, fc);
    const float g = 1.f - std::exp (-twoPi * fc / sr);
    const float x = std::tanh (in - k * s[3]);
    s[0] += g * (x - std::tanh (s[0]));
    s[1] += g * (std::tanh (s[0]) - std::tanh (s[1]));
    s[2] += g * (std::tanh (s[1]) - std::tanh (s[2]));
    s[3] += g * (std::tanh (s[2]) - std::tanh (s[3]));
    return s[3];
}

AudioProcessorValueTreeState::ParameterLayout DeanSynthAudioProcessor::createLayout()
{
    AudioProcessorValueTreeState::ParameterLayout layout;
    auto addF = [&] (const char* id, const char* name, float lo, float hi, float def, float skew = 1.f, float step = 0.f)
    {
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name,
                    NormalisableRange<float> (lo, hi, step, skew), def));
    };

    addF ("wave1", "Osc1 Saw>Square", 0.f, 1.f, 0.f);
    addF ("wave2", "Osc2 Saw>Square", 0.f, 1.f, 0.f);
    addF ("detune", "Osc2 Detune (cents)", -50.f, 50.f, 12.f);
    addF ("osc2semi", "Osc2 Semitones", -24.f, 24.f, 0.f, 1.f, 1.f);
    addF ("sub", "Sub Level", 0.f, 1.f, 0.3f);
    addF ("cutoff", "Cutoff", 20.f, 18000.f, 2500.f, 0.3f);
    addF ("res", "Resonance", 0.f, 1.f, 0.3f);
    addF ("fenv", "Filter Env Amount", 0.f, 1.f, 0.4f);
    addF ("fdecay", "Filter Env Decay", 0.01f, 3.f, 0.4f, 0.4f);
    addF ("drive", "Drive", 0.f, 1.f, 0.3f);
    addF ("attack", "Attack", 0.001f, 5.f, 0.005f, 0.3f);
    addF ("decay", "Decay", 0.01f, 5.f, 0.4f, 0.4f);
    addF ("sustain", "Sustain", 0.f, 1.f, 0.8f);
    addF ("release", "Release", 0.01f, 8.f, 0.3f, 0.4f);
    addF ("glide", "Glide (s)", 0.f, 2.f, 0.f, 0.5f);
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "mono", 1 }, "Mono / Legato", false));
    const StringArray shapes { "Sine", "Triangle", "Saw", "Square", "S&H" };
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "lfoShape", 1 }, "LFO1 Shape", shapes, 0));
    addF ("lfoRate", "LFO1 Rate", 0.05f, 30.f, 5.f, 0.4f);
    addF ("vibrato", "LFO1 > Pitch", 0.f, 1.f, 0.f);
    addF ("lfoCut", "LFO1 > Cutoff", 0.f, 1.f, 0.f);
    addF ("lfoAmp", "LFO1 > Volume", 0.f, 1.f, 0.f);
    addF ("lfoWave", "LFO1 > Timbre", 0.f, 1.f, 0.f);
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "lfo2Shape", 1 }, "LFO2 Shape", shapes, 1));
    addF ("lfo2Rate", "LFO2 Rate", 0.05f, 30.f, 2.f, 0.4f);
    addF ("lfo2Pitch", "LFO2 > Pitch", 0.f, 1.f, 0.f);
    addF ("lfo2Cut", "LFO2 > Cutoff", 0.f, 1.f, 0.f);
    addF ("lfo2Amp", "LFO2 > Volume", 0.f, 1.f, 0.f);
    addF ("lfo2Wave", "LFO2 > Timbre", 0.f, 1.f, 0.f);
    addF ("chorus", "Chorus", 0.f, 1.f, 0.3f);
    addF ("delayTime", "Delay Time (s)", 0.05f, 1.f, 0.375f);
    addF ("delayMix", "Delay Mix", 0.f, 1.f, 0.2f);
    addF ("reverb", "Reverb Mix", 0.f, 1.f, 0.3f);
    addF ("revSize", "Reverb Size", 0.f, 1.f, 0.7f);
    addF ("master", "Master", 0.f, 1.f, 0.7f);
    addF ("eqLowFreq", "EQ Low Freq", 40.f, 400.f, 120.f, 0.5f);
    addF ("eqLowGain", "EQ Low Gain", -15.f, 15.f, 0.f);
    addF ("eqMidFreq", "EQ Mid Freq", 200.f, 8000.f, 1000.f, 0.4f);
    addF ("eqMidGain", "EQ Mid Gain", -15.f, 15.f, 0.f);
    addF ("eqMidQ", "EQ Mid Q", 0.3f, 4.f, 0.8f, 0.6f);
    addF ("eqHighFreq", "EQ High Freq", 2000.f, 16000.f, 6000.f, 0.5f);
    addF ("eqHighGain", "EQ High Gain", -15.f, 15.f, 0.f);
    return layout;
}

DeanSynthAudioProcessor::DeanSynthAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
}

bool DeanSynthAudioProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == AudioChannelSet::stereo();
}

void DeanSynthAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    for (auto& v : voices)
    {
        v.env.setSampleRate (sr);
        v.fenv.setSampleRate (sr);
        v.active = v.gate = false;
        v.lad.reset();
    }
    noteStack.clear();
    delayL.assign ((size_t) (sr * 2.0), 0.f);
    delayR.assign ((size_t) (sr * 2.0), 0.f);
    writePos = 0;

    dsp::ProcessSpec spec { sr, (uint32) samplesPerBlock, 2 };
    chorus.prepare (spec);
    chorus.setRate (0.8f);
    chorus.setDepth (0.35f);
    chorus.setCentreDelay (7.f);
    chorus.setFeedback (0.f);
    reverb.reset();
    for (auto& band : eq) for (auto& f : band) f.reset();
    lfoPhase = lfo2Phase = 0.0;
    lfoHeld1 = lfoHeld2 = 0.f;
}

void DeanSynthAudioProcessor::readParams()
{
    auto get = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    p.wave1 = get ("wave1");   p.wave2 = get ("wave2");   p.detune = get ("detune");
    p.osc2semi = get ("osc2semi"); p.sub = get ("sub");
    p.cutoff = get ("cutoff"); p.res = get ("res");       p.fenv = get ("fenv");
    p.fdecay = get ("fdecay"); p.drive = get ("drive");
    p.attack = get ("attack"); p.decay = get ("decay");   p.sustain = get ("sustain");
    p.release = get ("release"); p.glide = get ("glide"); p.mono = get ("mono") > 0.5f;
    p.lfoRate = get ("lfoRate"); p.vibrato = get ("vibrato"); p.lfoCut = get ("lfoCut");
    p.chorus = get ("chorus"); p.delayTime = get ("delayTime"); p.delayMix = get ("delayMix");
    p.reverb = get ("reverb"); p.revSize = get ("revSize");   p.master = get ("master");
    p.lfoShape = roundToInt (get ("lfoShape")); p.lfo2Shape = roundToInt (get ("lfo2Shape"));
    p.lfoAmp = get ("lfoAmp");   p.lfoWave = get ("lfoWave");
    p.lfo2Rate = get ("lfo2Rate"); p.lfo2Pitch = get ("lfo2Pitch"); p.lfo2Cut = get ("lfo2Cut");
    p.lfo2Amp = get ("lfo2Amp"); p.lfo2Wave = get ("lfo2Wave");
    p.eqLowFreq = get ("eqLowFreq");   p.eqLowGain = get ("eqLowGain");
    p.eqMidFreq = get ("eqMidFreq");   p.eqMidGain = get ("eqMidGain");   p.eqMidQ = get ("eqMidQ");
    p.eqHighFreq = get ("eqHighFreq"); p.eqHighGain = get ("eqHighGain");

    for (auto& v : voices)
    {
        v.env.setParameters ({ p.attack, p.decay, p.sustain, p.release });
        v.fenv.setParameters ({ 0.003f, p.fdecay, 0.f, p.release });
    }
}

//==============================================================================
void DeanSynthAudioProcessor::startVoice (Voice& v)
{
    v.active = true;
    v.gate = true;
    v.age = ++counter;
    v.p1 = v.p2 = v.p3 = 0.0;
    v.lad.reset();
    v.env.noteOn();
    v.fenv.noteOn();
}

void DeanSynthAudioProcessor::releaseVoice (Voice& v)
{
    v.gate = false;
    v.env.noteOff();
    v.fenv.noteOff();
}

void DeanSynthAudioProcessor::noteOn (int note, float vel)
{
    const double f = MidiMessage::getMidiNoteInHertz (note);
    const double startF = (p.glide > 0.001f && lastFreq > 0.0) ? lastFreq : f;

    if (p.mono)
    {
        noteStack.erase (std::remove (noteStack.begin(), noteStack.end(), note), noteStack.end());
        noteStack.push_back (note);
        auto& v = voices[0];
        const bool legato = v.active && v.gate;
        v.note = note;
        v.target = f;
        v.vel = vel;
        if (! legato)
        {
            v.freq = startF;
            startVoice (v);
        }
    }
    else
    {
        Voice* chosen = nullptr;
        for (auto& v : voices)
            if (! v.active) { chosen = &v; break; }
        if (chosen == nullptr)
        {
            chosen = &voices[0];
            for (auto& v : voices)
                if (v.age < chosen->age) chosen = &v;
        }
        chosen->note = note;
        chosen->target = f;
        chosen->freq = startF;
        chosen->vel = vel;
        startVoice (*chosen);
    }
    lastFreq = f;
}

void DeanSynthAudioProcessor::noteOff (int note)
{
    if (p.mono)
    {
        noteStack.erase (std::remove (noteStack.begin(), noteStack.end(), note), noteStack.end());
        auto& v = voices[0];
        if (! noteStack.empty())
        {
            v.note = noteStack.back();
            v.target = MidiMessage::getMidiNoteInHertz (v.note);
            lastFreq = v.target;
        }
        else if (v.gate)
            releaseVoice (v);
    }
    else
    {
        for (auto& v : voices)
            if (v.gate && v.note == note)
                releaseVoice (v);
    }
}

void DeanSynthAudioProcessor::handleMidi (const MidiMessage& m)
{
    if (m.isNoteOn())            noteOn (m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff())      noteOff (m.getNoteNumber());
    else if (m.isAllNotesOff() || m.isAllSoundOff())
    {
        noteStack.clear();
        for (auto& v : voices) if (v.gate) releaseVoice (v);
    }
}

//==============================================================================
namespace
{
float lfoWaveValue (int shape, double ph, float held)
{
    switch (shape)
    {
        case 0:  return std::sin (twoPi * (float) ph);
        case 1:  return (float) (2.0 * std::abs (2.0 * ph - 1.0) - 1.0);
        case 2:  return (float) (2.0 * ph - 1.0);
        case 3:  return ph < 0.5 ? 1.f : -1.f;
        default: return held;
    }
}

void advanceLfo (double& ph, double inc, float& held, uint32_t& rng)
{
    ph += inc;
    if (ph >= 1.0)
    {
        ph -= 1.0;
        rng = rng * 1664525u + 1013904223u;
        held = (float) (rng >> 8) / 8388608.f - 1.f;
    }
}
} // namespace

void DeanSynthAudioProcessor::render (float* L, float* R, int start, int num)
{
    const float srf = (float) sr;
    const float glideCoef = p.glide > 0.001f ? 1.f - std::exp (-1.f / (p.glide * srf * 0.25f)) : 1.f;
    const double lfoInc1 = p.lfoRate / sr, lfoInc2 = p.lfo2Rate / sr;
    const float driveGain = 1.f + p.drive * 8.f;
    const float driveTrim = 0.5f / (1.f + p.drive * 0.6f);
    const double osc2Mul = std::exp2 (p.osc2semi / 12.0 + p.detune / 1200.0);
    const float depth1 = p.vibrato * p.vibrato * 12.f;      // semitones
    const float depth2 = p.lfo2Pitch * p.lfo2Pitch * 12.f;

    for (int i = 0; i < num; ++i)
    {
        const float l1 = lfoWaveValue (p.lfoShape, lfoPhase, lfoHeld1);
        const float l2 = lfoWaveValue (p.lfo2Shape, lfo2Phase, lfoHeld2);
        advanceLfo (lfoPhase, lfoInc1, lfoHeld1, rngState);
        advanceLfo (lfo2Phase, lfoInc2, lfoHeld2, rngState);

        const double pitchMul = std::exp2 ((l1 * depth1 + l2 * depth2) / 12.0);
        const float cutOct = (l1 * p.lfoCut + l2 * p.lfo2Cut) * 2.f;
        const float ampMod = (1.f - p.lfoAmp * (0.5f + 0.5f * l1)) * (1.f - p.lfo2Amp * (0.5f + 0.5f * l2));
        const float shapeMod = (l1 * p.lfoWave + l2 * p.lfo2Wave) * 0.5f;
        const float w1 = jlimit (0.f, 1.f, p.wave1 + shapeMod);
        const float w2 = jlimit (0.f, 1.f, p.wave2 + shapeMod);

        float mix = 0.f;
        for (auto& v : voices)
        {
            if (! v.active) continue;

            v.freq += (v.target - v.freq) * glideCoef;
            const double f = v.freq * pitchMul;
            const double dt1 = f / sr;
            const double dt2 = f * osc2Mul / sr;

            const float o1 = osc (v.p1, dt1, w1);
            const float o2 = osc (v.p2, dt2, w2);
            const float sub = std::sin (twoPi * (float) v.p3);
            v.p3 += dt1 * 0.5;
            if (v.p3 >= 1.0) v.p3 -= 1.0;

            const float src = (o1 + o2 * 0.8f + sub * p.sub) * 0.35f;

            const float fe = v.fenv.getNextSample();
            const float ae = v.env.getNextSample();
            const float fc = p.cutoff * std::exp2 (p.fenv * fe * 5.f + cutOct);

            float y = v.lad.process (src, fc, p.res * 4.f, srf);
            y = std::tanh (y * driveGain) * driveTrim * 2.f;

            mix += y * ae * v.vel;
            if (! v.env.isActive()) v.active = false;
        }
        L[start + i] = R[start + i] = mix * ampMod * p.master;
    }
}

void DeanSynthAudioProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();
    readParams();

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);

    int pos = 0;
    for (const auto meta : midi)
    {
        const int t = jlimit (0, n, meta.samplePosition);
        if (t > pos) { render (L, R, pos, t - pos); pos = t; }
        handleMidi (meta.getMessage());
    }
    if (pos < n) render (L, R, pos, n - pos);

    // chorus
    if (p.chorus > 0.01f)
    {
        chorus.setMix (p.chorus * 0.6f);
        dsp::AudioBlock<float> block (buffer);
        chorus.process (dsp::ProcessContextReplacing<float> (block));
    }

    // ping-pong delay
    if (p.delayMix > 0.001f)
    {
        const int size = (int) delayL.size();
        const int d = jlimit (1, size - 1, (int) (p.delayTime * sr));
        for (int i = 0; i < n; ++i)
        {
            const int rp = (writePos - d + size) % size;
            const float rl = delayL[(size_t) rp], rr = delayR[(size_t) rp];
            const float in = 0.5f * (L[i] + R[i]);
            delayL[(size_t) writePos] = in + rr * 0.45f;
            delayR[(size_t) writePos] = rl * 0.45f;
            L[i] += rl * p.delayMix;
            R[i] += rr * p.delayMix;
            writePos = (writePos + 1) % size;
        }
    }

    // reverb
    if (p.reverb > 0.001f)
    {
        Reverb::Parameters rp;
        rp.roomSize = p.revSize;
        rp.damping = 0.45f;
        rp.wetLevel = p.reverb * 0.4f;
        rp.dryLevel = 1.f - p.reverb * 0.3f;
        rp.width = 1.f;
        reverb.setParameters (rp);
        reverb.processStereo (L, R, n);
    }

    // 3-band EQ
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            eq[0][ch].set (Biquad::LowShelf,  sr, p.eqLowFreq,  p.eqLowGain,  0.7);
            eq[1][ch].set (Biquad::Peak,      sr, p.eqMidFreq,  p.eqMidGain,  p.eqMidQ);
            eq[2][ch].set (Biquad::HighShelf, sr, p.eqHighFreq, p.eqHighGain, 0.7);
        }
        for (int i = 0; i < n; ++i)
        {
            L[i] = eq[2][0].process (eq[1][0].process (eq[0][0].process (L[i])));
            R[i] = eq[2][1].process (eq[1][1].process (eq[0][1].process (R[i])));
        }
    }
}

//==============================================================================
int DeanSynthAudioProcessor::getNumPrograms() { return (int) presets().size(); }

const String DeanSynthAudioProcessor::getProgramName (int index)
{
    return isPositiveAndBelow (index, getNumPrograms()) ? presets()[(size_t) index].name : "";
}

void DeanSynthAudioProcessor::setCurrentProgram (int index)
{
    if (! isPositiveAndBelow (index, getNumPrograms())) return;
    currentProgram = index;

    for (auto* prm : getParameters())
        if (auto* r = dynamic_cast<RangedAudioParameter*> (prm))
            r->setValueNotifyingHost (r->getDefaultValue());

    for (auto& kv : presets()[(size_t) index].values)
        if (auto* r = apvts.getParameter (kv.first))
            r->setValueNotifyingHost (r->convertTo0to1 (kv.second));
}

void DeanSynthAudioProcessor::getStateInformation (MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void DeanSynthAudioProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (ValueTree::fromXml (*xml));
}

AudioProcessorEditor* DeanSynthAudioProcessor::createEditor() { return new DeanSynthAudioProcessorEditor (*this); }

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DeanSynthAudioProcessor(); }
