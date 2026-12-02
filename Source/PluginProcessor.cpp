#include "PluginProcessor.h"
#include "VegaUI.h"

namespace
{
    const juce::StringArray ranges { "32'", "16'", "8'", "4'" };
    const juce::StringArray waves  { "Triangle", "Saw", "Square", "Pulse" };
    constexpr float rangeSemis[] { -24.0f, -12.0f, 0.0f, 12.0f };
}

VegaBassProcessor::VegaBassProcessor()
    : VegaProcessorBase (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true),
                         createLayout(), factoryPresets())
{
    for (int i = 0; i < 3; ++i)
    {
        const auto n = juce::String (i + 1);
        pRange[i] = raw ("range" + n); pWave[i] = raw ("wave" + n); pLevel[i] = raw ("level" + n);
    }
    pDetune[0] = raw ("detune2"); pDetune[1] = raw ("detune3");
    pNoise = raw ("noise");
    pCutoff = raw ("cutoff"); pEmph = raw ("emphasis"); pContour = raw ("contour"); pKey = raw ("keytrack"); pVelF = raw ("velfilter");
    pFA = raw ("fAttack"); pFD = raw ("fDecay"); pFS = raw ("fSustain");
    pAA = raw ("aAttack"); pAD = raw ("aDecay"); pAS = raw ("aSustain"); pAR = raw ("aRelease");
    pGlide = raw ("glide"); pLegato = raw ("legato"); pDrive = raw ("drive"); pOut = raw ("output");
    held.reserve (128);
}

APVTS::ParameterLayout VegaBassProcessor::createLayout()
{
    using namespace vega;
    APVTS::ParameterLayout l;
    l.add (choiceParam ("range1", "Osc 1 Range", ranges, 1));
    l.add (choiceParam ("wave1",  "Osc 1 Wave",  waves, 1));
    l.add (floatParam  ("level1", "Osc 1 Level", 0, 1, 1.0f, 0, "%"));
    l.add (floatParam  ("noise",  "Noise", 0, 1, 0.0f, 0, "%"));
    l.add (choiceParam ("range2", "Osc 2 Range", ranges, 1));
    l.add (choiceParam ("wave2",  "Osc 2 Wave",  waves, 1));
    l.add (floatParam  ("detune2", "Osc 2 Detune", -7, 7, 0.08f, 0, "st"));
    l.add (floatParam  ("level2", "Osc 2 Level", 0, 1, 0.7f, 0, "%"));
    l.add (choiceParam ("range3", "Osc 3 Range", ranges, 0));
    l.add (choiceParam ("wave3",  "Osc 3 Wave",  waves, 2));
    l.add (floatParam  ("detune3", "Osc 3 Detune", -7, 7, -0.05f, 0, "st"));
    l.add (floatParam  ("level3", "Osc 3 Level", 0, 1, 0.45f, 0, "%"));

    l.add (floatParam ("cutoff",   "Cutoff", 30, 12000, 420, 700, "Hz", 0));
    l.add (floatParam ("emphasis", "Emphasis", 0, 1, 0.35f, 0, "%"));
    l.add (floatParam ("contour",  "Contour", 0, 1, 0.5f, 0, "%"));
    l.add (floatParam ("keytrack", "Key Track", 0, 1, 0.33f, 0, "%"));
    l.add (floatParam ("fAttack",  "Filter Attack", 0.001f, 5, 0.003f, 0.2f, "s", 3));
    l.add (floatParam ("fDecay",   "Filter Decay", 0.01f, 5, 0.35f, 0.5f, "s"));
    l.add (floatParam ("fSustain", "Filter Sustain", 0, 1, 0.2f, 0, "%"));
    l.add (floatParam ("velfilter","Velocity", 0, 1, 0.3f, 0, "%"));

    l.add (floatParam ("aAttack",  "Amp Attack", 0.001f, 5, 0.002f, 0.2f, "s", 3));
    l.add (floatParam ("aDecay",   "Amp Decay", 0.01f, 5, 0.6f, 0.5f, "s"));
    l.add (floatParam ("aSustain", "Amp Sustain", 0, 1, 0.85f, 0, "%"));
    l.add (floatParam ("aRelease", "Amp Release", 0.005f, 5, 0.08f, 0.4f, "s", 3));

    l.add (floatParam ("glide",  "Glide", 0, 1, 0.04f, 0.15f, "s", 3));
    l.add (boolParam  ("legato", "Legato", true));
    l.add (floatParam ("drive",  "Drive", 0, 1, 0.2f, 0, "%"));
    l.add (floatParam ("output", "Output", -24, 6, 0, 0, "dB", 1));
    return l;
}

std::vector<VegaPreset> VegaBassProcessor::factoryPresets()
{
    return {
        { "Vega Deep House Bass", {} },
        { "Round Sub",       { { "wave1", 0 }, { "level2", 0 }, { "wave3", 0 }, { "level3", 0.4f }, { "cutoff", 320 }, { "emphasis", 0.1f },
                               { "contour", 0.2f }, { "drive", 0.1f } } },
        { "Funky Pluck",     { { "cutoff", 240 }, { "emphasis", 0.55f }, { "contour", 0.75f }, { "fDecay", 0.18f }, { "fSustain", 0 },
                               { "aDecay", 0.4f }, { "aSustain", 0.6f }, { "glide", 0.0f } } },
        { "Squelch",         { { "wave1", 2 }, { "wave2", 2 }, { "level3", 0 }, { "cutoff", 300 }, { "emphasis", 0.8f }, { "contour", 0.7f },
                               { "fDecay", 0.25f }, { "fSustain", 0.05f }, { "drive", 0.45f }, { "glide", 0.08f } } },
        { "Fat Three Saws",  { { "wave3", 1 }, { "range3", 1 }, { "detune2", 0.11f }, { "detune3", -0.13f }, { "level3", 0.7f },
                               { "cutoff", 900 }, { "emphasis", 0.2f }, { "contour", 0.3f } } },
        { "Disco Octave",    { { "range2", 2 }, { "level2", 0.6f }, { "level3", 0.2f }, { "cutoff", 700 }, { "contour", 0.5f },
                               { "fDecay", 0.2f }, { "fSustain", 0.1f }, { "aSustain", 0.7f }, { "glide", 0.0f } } },
        { "Chicago Lead",    { { "range1", 2 }, { "range2", 3 }, { "wave2", 2 }, { "level2", 0.45f }, { "level3", 0 }, { "cutoff", 1500 },
                               { "emphasis", 0.3f }, { "contour", 0.35f }, { "aAttack", 0.01f }, { "aRelease", 0.25f }, { "glide", 0.12f } } },
        { "Soft Pad Bass",   { { "wave1", 0 }, { "wave2", 1 }, { "level2", 0.35f }, { "level3", 0.3f }, { "cutoff", 260 }, { "emphasis", 0.15f },
                               { "contour", 0.25f }, { "fAttack", 0.08f }, { "aAttack", 0.03f }, { "aRelease", 0.4f } } },
    };
}

void VegaBassProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    ampEnv.fs = filtEnv.fs = sampleRate;
    ampEnv.value = filtEnv.value = 0; ampEnv.stage = filtEnv.stage = vbass::Envelope::Idle;
    ladder.reset();
    dc.prepare (sampleRate);
    held.clear(); gate = false;
    cutoffSm.reset (sampleRate, 0.01); cutoffSm.setCurrentAndTargetValue (pCutoff->load());
    outGain.reset (sampleRate, 0.03);  outGain.setCurrentAndTargetValue (vega::dbToGain (pOut->load()));
    keyboardState.reset();
}

void VegaBassProcessor::handleMidi (const juce::MidiMessage& m)
{
    const bool legato = pLegato->load() > 0.5f;
    if (m.isNoteOn())
    {
        const bool wasHeld = ! held.empty();
        held.erase (std::remove (held.begin(), held.end(), m.getNoteNumber()), held.end());
        held.push_back (m.getNoteNumber());
        currentNote = m.getNoteNumber();
        targetPitch = (float) currentNote;
        const bool doGlide = pGlide->load() > 0.0005f && (wasHeld || ! legato);
        if (! doGlide) pitch = targetPitch;
        if (! wasHeld || ! legato)
        {
            velocity = m.getFloatVelocity();
            ampEnv.gateOn(); filtEnv.gateOn();
        }
        gate = true;
    }
    else if (m.isNoteOff())
    {
        held.erase (std::remove (held.begin(), held.end(), m.getNoteNumber()), held.end());
        if (held.empty())
        {
            gate = false;
            ampEnv.gateOff(); filtEnv.gateOff();
        }
        else if (m.getNoteNumber() == currentNote)
        {
            currentNote = held.back();          // fall back to the last key still held
            targetPitch = (float) currentNote;
            if (pGlide->load() <= 0.0005f) pitch = targetPitch;
        }
    }
    else if (m.isAllNotesOff() || m.isAllSoundOff())
    {
        held.clear(); gate = false; ampEnv.gateOff(); filtEnv.gateOff();
    }
    else if (m.isPitchWheel())
        bend = ((float) m.getPitchWheelValue() - 8192.0f) / 8192.0f * 2.0f;
}

void VegaBassProcessor::render (float* L, float* R, int start, int num)
{
    int wave[3], range[3]; float level[3];
    for (int i = 0; i < 3; ++i)
    {
        wave[i] = (int) pWave[i]->load(); range[i] = (int) pRange[i]->load(); level[i] = pLevel[i]->load();
    }
    const float det2 = pDetune[0]->load(), det3 = pDetune[1]->load(), noiseLvl = pNoise->load();
    const float k = pEmph->load() * 4.1f;
    const float contour = pContour->load() * 6.0f;           // up to 6 octaves of envelope sweep
    const float keyAmt = pKey->load(), velAmt = pVelF->load() * 2.0f;
    const float glide = pGlide->load();
    const float glideCoef = glide > 0.0005f ? (float) std::exp (-1.0 / (glide * sr / 4.0)) : 0.0f;
    const float drive = pDrive->load();
    const float driveG = 1.0f + drive * 7.0f, driveComp = 1.0f / std::pow (driveG, 0.7f);
    const float oscNorm = 0.75f / std::max (0.6f, level[0] + level[1] + level[2] + noiseLvl);
    const float nyq = (float) (sr * 0.45);

    for (int i = start; i < start + num; ++i)
    {
        pitch = targetPitch + (pitch - targetPitch) * glideCoef;
        const float base = pitch + bend;

        const float detunes[3] { 0.0f, det2, det3 };
        float mix = 0;
        for (int o = 0; o < 3; ++o)
        {
            if (level[o] <= 0.0001f) continue;
            const float f = 440.0f * std::pow (2.0f, (base + rangeSemis[range[o]] + detunes[o] - 69.0f) / 12.0f);
            mix += level[o] * osc[o].next (wave[o], std::min (0.49, (double) f / sr));
        }
        if (noiseLvl > 0) mix += noiseLvl * (noise.nextFloat() * 2.0f - 1.0f);
        mix *= oscNorm;

        const float fe = filtEnv.next(), ae = ampEnv.next();
        const float octaves = contour * fe + keyAmt * (base - 48.0f) / 12.0f + velAmt * (velocity - 0.5f);
        const float fc = juce::jlimit (20.0f, nyq, cutoffSm.getNextValue() * std::pow (2.0f, octaves));
        const float g = (float) std::tan (juce::MathConstants<double>::pi * fc / sr);
        float y = ladder.process (mix, g, k) * (1.0f + k * 0.3f);

        y = std::tanh (y * driveG) * driveComp;
        y = dc.process (y * ae) * outGain.getNextValue();
        L[i] = y; R[i] = y;
    }
}

void VegaBassProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    keyboardState.processNextMidiBuffer (midi, 0, n, true);
    buffer.clear();
    if (buffer.getNumChannels() < 2) return;

    ampEnv.set  (pAA->load(), pAD->load(), pAS->load(), pAR->load());
    filtEnv.set (pFA->load(), pFD->load(), pFS->load(), pAR->load());
    cutoffSm.setTargetValue (pCutoff->load());
    outGain.setTargetValue (vega::dbToGain (pOut->load()));

    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getWritePointer (1);
    int pos = 0;
    for (const auto meta : midi)
    {
        const int when = juce::jlimit (0, n, meta.samplePosition);
        if (when > pos) { render (L, R, pos, when - pos); pos = when; }
        handleMidi (meta.getMessage());
    }
    if (pos < n) render (L, R, pos, n - pos);
}

juce::AudioProcessorEditor* VegaBassProcessor::createEditor()
{
    using C = VegaControl;
    VegaEditorSpec spec;
    spec.product = "BASS  VB-3";
    spec.keyboard = true;
    spec.sections = {
        { "OSC 1",  2, 2, 78, { { C::Choice, "range1", "Range" }, { C::Choice, "wave1", "Wave" }, { C::Knob, "level1", "Level" }, { C::Knob, "noise", "Noise" } } },
        { "OSC 2",  2, 2, 78, { { C::Choice, "range2", "Range" }, { C::Choice, "wave2", "Wave" }, { C::Knob, "detune2", "Detune" }, { C::Knob, "level2", "Level" } } },
        { "OSC 3",  2, 2, 78, { { C::Choice, "range3", "Range" }, { C::Choice, "wave3", "Wave" }, { C::Knob, "detune3", "Detune" }, { C::Knob, "level3", "Level" } } },
        { "FILTER", 4, 2, 78, { { C::Knob, "cutoff", "Cutoff" }, { C::Knob, "emphasis", "Emphasis" }, { C::Knob, "contour", "Contour" }, { C::Knob, "keytrack", "Key Track" },
                                { C::Knob, "fAttack", "Attack" }, { C::Knob, "fDecay", "Decay" }, { C::Knob, "fSustain", "Sustain" }, { C::Knob, "velfilter", "Velocity" } } },
        { "AMP",    2, 2, 78, { { C::Knob, "aAttack", "Attack" }, { C::Knob, "aDecay", "Decay" }, { C::Knob, "aSustain", "Sustain" }, { C::Knob, "aRelease", "Release" } } },
        { "GLIDE",  1, 2, 78, { { C::Knob, "glide", "Glide" }, { C::Toggle, "legato", "Legato" } } },
        { "OUTPUT", 1, 2, 78, { { C::Knob, "drive", "Drive" }, { C::Knob, "output", "Output" } } },
    };
    return new VegaEditor (*this, std::move (spec));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VegaBassProcessor(); }
