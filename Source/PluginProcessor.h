#pragma once
// =====================================================================
//  Vega Productions — BASS (VB-3)
//  Monophonic 3-oscillator bass synth: 24 dB ladder filter with
//  emphasis + contour, ADSR envelopes, glide and legato.
// =====================================================================
#include "VegaCommon.h"

namespace vbass
{
    // attack / decay / sustain / release envelope with exponential segments
    struct Envelope
    {
        enum Stage { Idle, Attack, Decay, Sustain, Release } stage = Idle;
        float value = 0, attackInc = 0.01f, decayCoef = 0.999f, releaseCoef = 0.999f, sustain = 0.7f;
        double fs = 48000;

        void set (float a, float d, float s, float r)
        {
            attackInc   = (float) (1.0 / std::max (1.0, a * fs));
            decayCoef   = (float) std::exp (-1.0 / std::max (1.0, d * fs / 5.0));   // ~ -43 dB after d seconds
            releaseCoef = (float) std::exp (-1.0 / std::max (1.0, r * fs / 5.0));
            sustain = s;
        }
        void gateOn()  { stage = Attack; }
        void gateOff() { if (stage != Idle) stage = Release; }
        float next()
        {
            switch (stage)
            {
                case Attack:  value += attackInc; if (value >= 1.0f) { value = 1.0f; stage = Decay; } break;
                case Decay:   value = sustain + (value - sustain) * decayCoef; if (value - sustain < 1.0e-4f) stage = Sustain; break;
                case Sustain: value = sustain; break;
                case Release: value *= releaseCoef; if (value < 1.0e-5f) { value = 0; stage = Idle; } break;
                case Idle:    break;
            }
            return value;
        }
    };

    // band-limited oscillator (polyBLEP)
    struct Osc
    {
        double phase = 0;
        static float blep (double t, double dt)
        {
            if (t < dt)       { t /= dt; return (float) (t + t - t * t - 1.0); }
            if (t > 1.0 - dt) { t = (t - 1.0) / dt; return (float) (t * t + t + t + 1.0); }
            return 0.0f;
        }
        float next (int wave, double dt)
        {
            float y = 0;
            switch (wave)
            {
                case 0: y = (float) (phase < 0.5 ? 4.0 * phase - 1.0 : 3.0 - 4.0 * phase); break;          // triangle
                case 1: y = (float) (2.0 * phase - 1.0) - blep (phase, dt); break;                         // saw
                case 2:                                                                                    // square
                case 3:                                                                                    // narrow pulse
                {
                    const double w = wave == 2 ? 0.5 : 0.25;
                    y = phase < w ? 1.0f : -1.0f;
                    y += blep (phase, dt);
                    double t2 = phase - w; if (t2 < 0) t2 += 1.0;
                    y -= blep (t2, dt);
                    if (wave == 3) y += 0.5f;   // re-centre the pulse
                    break;
                }
                default: break;
            }
            phase += dt; if (phase >= 1.0) phase -= 1.0;
            return y;
        }
    };

    // zero-delay-feedback 4-pole ladder with a saturating input stage
    struct Ladder
    {
        float s[4] {};
        void reset() { std::fill (std::begin (s), std::end (s), 0.0f); }
        float process (float x, float g, float k)
        {
            const float G = g / (1.0f + g), b = 1.0f / (1.0f + g);
            const float G2 = G * G, G3 = G2 * G, G4 = G3 * G;
            const float S = G3 * b * s[0] + G2 * b * s[1] + G * b * s[2] + b * s[3];
            const float y4est = (G4 * x + S) / (1.0f + k * G4);
            float u = std::tanh ((x - k * y4est) * 1.2f) / 1.2f;
            for (int i = 0; i < 4; ++i)
            {
                const float v = (u - s[i]) * G;
                const float y = v + s[i];
                s[i] = y + v;
                u = y;
            }
            return u;
        }
    };
}

class VegaBassProcessor : public VegaProcessorBase
{
public:
    VegaBassProcessor();
    using VegaProcessorBase::processBlock;
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override
    {
        return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
    }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;

    static APVTS::ParameterLayout createLayout();
    static std::vector<VegaPreset> factoryPresets();

private:
    void handleMidi (const juce::MidiMessage&);
    void render (float* L, float* R, int start, int num);

    // note stack (last-note priority, like the original)
    std::vector<int> held;
    int currentNote = 36;
    float targetPitch = 36, pitch = 36, velocity = 0.8f, bend = 0;
    bool gate = false;

    vbass::Osc osc[3];
    vbass::Ladder ladder;
    vbass::Envelope ampEnv, filtEnv;
    vega::DcBlocker dc;
    juce::Random noise;
    juce::SmoothedValue<float> cutoffSm, outGain;
    double sr = 48000;

    std::atomic<float> *pRange[3], *pWave[3], *pLevel[3], *pDetune[2], *pNoise,
                       *pCutoff, *pEmph, *pContour, *pKey, *pVelF, *pFA, *pFD, *pFS,
                       *pAA, *pAD, *pAS, *pAR, *pGlide, *pLegato, *pDrive, *pOut;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VegaBassProcessor)
};
