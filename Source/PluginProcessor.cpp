/*
  ==============================================================================
    PluginProcessor.cpp
    Elements - Audio Plugin Processor Implementation
  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

// ==============================================================================
// CONSTRUCTOR / DESTRUCTOR
// ==============================================================================

juce::AudioProcessorValueTreeState::ParameterLayout
ElementsAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // =====================================================================
    // 1. SYNTH PARAMETERS
    // =====================================================================

    // Filter Cutoff: 20 Hz – 20 kHz, default 2000 Hz. Skew 0.3 puts the knob
    // midpoint at ~2 kHz and only ~24% of the travel below 200 Hz (where a
    // lowpass silences almost any note). A "geometric centre" taper
    // (setSkewForCentre(632)) was tried and reverted: it made the dead sub-200Hz
    // zone 39% of the knob.
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"filterCutoff", 1},
        "Cutoff",
        juce::NormalisableRange<float>(20.0f, 20000.0f, 0.1f, 0.3f),
        2000.0f,
        juce::String(),
        juce::AudioProcessorParameter::genericParameter,
        [](float v, int) { return (v >= 1000.0f) ? juce::String(v / 1000.0f, 1) + " kHz"
                                                   : juce::String(static_cast<int>(v)) + " Hz"; },
        nullptr));

    // Filter Resonance: 0.5 – 10, default 1.0
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"filterResonance", 1},
        "Resonance",
        juce::NormalisableRange<float>(0.5f, 10.0f, 0.01f, 1.0f),
        1.0f));

    // Filter Type: 0=Lowpass, 1=Highpass, 2=Bandpass
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"filterType", 1},
        "Filter Type",
        juce::StringArray{"Lowpass", "Highpass", "Bandpass"},
        0));

    // Filter Envelope: Attack
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"filterAttack", 1},
        "Filter Attack",
        juce::NormalisableRange<float>(0.001f, 2.0f, 0.001f, 0.4f),
        0.01f));

    // Filter Envelope: Decay
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"filterDecay", 1},
        "Filter Decay",
        juce::NormalisableRange<float>(0.001f, 2.0f, 0.001f, 0.4f),
        0.3f));

    // Filter Envelope: Sustain
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"filterSustain", 1},
        "Filter Sustain",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f, 1.0f),
        0.0f));

    // Filter Envelope: Release
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"filterRelease", 1},
        "Filter Release",
        juce::NormalisableRange<float>(0.001f, 2.0f, 0.001f, 0.4f),
        0.3f));

    // Filter Envelope: Amount
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"filterEnvAmount", 1},
        "Filter Env Amt",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f, 1.0f),
        0.0f));

    // Amp Envelope: Attack
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"ampAttack", 1},
        "Attack",
        juce::NormalisableRange<float>(0.001f, 2.0f, 0.001f, 0.4f),
        0.01f));

    // Amp Envelope: Decay
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"ampDecay", 1},
        "Decay",
        juce::NormalisableRange<float>(0.001f, 2.0f, 0.001f, 0.4f),
        0.1f));

    // Amp Envelope: Sustain
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"ampSustain", 1},
        "Sustain",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f, 1.0f),
        0.7f));

    // Amp Envelope: Release
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"ampRelease", 1},
        "Release",
        juce::NormalisableRange<float>(0.001f, 2.0f, 0.001f, 0.4f),
        0.3f));

    // =====================================================================
    // 2. 3D WORLD PARAMETERS
    // =====================================================================

    // Thickness: 0.1 (thin/bright) – 2.0 (thick/dark), default 0.5
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"thickness", 1},
        "Thickness",
        juce::NormalisableRange<float>(0.1f, 2.0f, 0.01f, 1.0f),
        0.5f,
        juce::String(),
        juce::AudioProcessorParameter::genericParameter,
        [](float v, int) { return juce::String(v, 2); },
        nullptr));

    // Rotation X: 0 – 360 degrees, default 0
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"rotationX", 1},
        "Rotation X",
        juce::NormalisableRange<float>(0.0f, 360.0f, 0.1f, 1.0f),
        0.0f,
        juce::String(),
        juce::AudioProcessorParameter::genericParameter,
        [](float v, int) { return juce::String(v, 1) + juce::String::fromUTF8("\xC2\xB0"); },
        nullptr));

    // Rotation Y: 0 – 360 degrees, default 0
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"rotationY", 1},
        "Rotation Y",
        juce::NormalisableRange<float>(0.0f, 360.0f, 0.1f, 1.0f),
        0.0f,
        juce::String(),
        juce::AudioProcessorParameter::genericParameter,
        [](float v, int) { return juce::String(v, 1) + juce::String::fromUTF8("\xC2\xB0"); },
        nullptr));

    // Rotation Z: 0 – 360 degrees, default 0
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"rotationZ", 1},
        "Rotation Z",
        juce::NormalisableRange<float>(0.0f, 360.0f, 0.1f, 1.0f),
        0.0f,
        juce::String(),
        juce::AudioProcessorParameter::genericParameter,
        [](float v, int) { return juce::String(v, 1) + juce::String::fromUTF8("\xC2\xB0"); },
        nullptr));

    // =====================================================================
    // 3. LIGHT INTENSITY PARAMETERS
    // =====================================================================

    // Key Light Intensity: 0.0 – 1.0, default 0.5 (equilibrium)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"lightIntensityKey", 1},
        "Key Intensity",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f, 1.0f),
        0.5f));

    // Fill Light Intensity: 0.0 – 1.0, default 0.5
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"lightIntensityFill", 1},
        "Fill Intensity",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f, 1.0f),
        0.5f));

    // Rim Light Intensity: 0.0 – 1.0, default 0.5
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"lightIntensityRim", 1},
        "Rim Intensity",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f, 1.0f),
        0.5f));

    // Light on/off (Key/Fill/Rim). Before v1.0.2 these were plain XML attributes
    // (lightEnabled0/1/2) that the host could not see; they are now automatable.
    // Defaults match the synth: Key on, Fill and Rim off.
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{"lightEnabledKey", 1}, "Key Light", true));
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{"lightEnabledFill", 1}, "Fill Light", false));
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{"lightEnabledRim", 1}, "Rim Light", false));

    // Envelope Mode: 0=Classic, 1=Physical
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"envMode", 1},
        "Envelope Mode",
        juce::StringArray{"Classic", "Physical"},
        0));

    // Deform / Wavefolding
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"deformAmount", 1},
        "Deform Amount",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"deformFrequency", 1},
        "Deform Frequency",
        juce::NormalisableRange<float>(0.5f, 10.0f, 0.1f),
        2.0f));

    // Noise Type: 0=Simplex, 1=Alligator, 2=Worley (default Simplex)
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"deformNoiseType", 1},
        "Noise Type",
        juce::StringArray{"Simplex", "Alligator", "Worley"},
        0));

    // Deform Rate: animation speed multiplier 0.0–3.0, default 1.0
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"deformRate", 1},
        "Deform Rate",
        juce::NormalisableRange<float>(0.0f, 3.0f, 0.01f, 0.7f),
        1.0f));

    // Volume: 0.0 – 1.0, default 0.95
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"volume", 1},
        "Volume",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.95f));

    // =====================================================================
    // 4. DUAL-OSCILLATOR MATERIAL MIXING PARAMETERS
    // =====================================================================

    // materialA and materialB are NOT APVTS parameters — managed as manual XML
    // attributes (same as geometry and blendMode) because DAW automation is not
    // needed and APVTS would cause stale-value conflicts on preset load.

    // Blend Mode: 0=Ring Mod, 1=AM, 2=XOR, 3=FM
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"blendMode", 1},
        "Blend Mode",
        juce::StringArray{"Ring Mod", "AM", "XOR", "FM"},
        0));

    // Mix Amount: 0.0-1.0 (dry/wet), default 0.0
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"mixAmount", 1},
        "Mix Amount",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f, 1.0f),
        0.0f,
        "%",
        juce::AudioProcessorParameter::genericParameter,
        [](float v, int) { return juce::String(static_cast<int>(v * 100)) + "%"; },
        nullptr));

    // AM Depth: 0.0-1.0, default 0.5
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"amDepth", 1},
        "AM Depth",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f, 1.0f),
        0.5f));

    // Oscillator B Detune: -100 to +100 cents, default 0
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"oscBDetune", 1},
        "Osc B Detune",
        juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f, 1.0f),
        0.0f,
        " cents",
        juce::AudioProcessorParameter::genericParameter,
        [](float v, int) { return juce::String(v, 1) + " cents"; },
        nullptr));

    // =====================================================================
    // 5. NOTE / PITCH PARAMETERS
    // =====================================================================

    // Transpose: -24 to +24 semitones, default 0. Applied once at noteOn
    // (not per-block) — a preset's register is a design choice, not a
    // physics-derived quantity, so it stays a plain semitone offset rather
    // than being tied to any material/geometry parameter.
    layout.add(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID{"transpose", 1},
        "Transpose",
        -24, 24,
        0,
        juce::String(),
        [](int v, int) { return (v == 0) ? juce::String("0 st")
                                          : juce::String(v > 0 ? "+" : "") + juce::String(v) + " st"; }));

    // =====================================================================
    // CHORUS — models up to kChorusMaxVoices total copies of the object
    // (the primary object counts as one voice) receding along a light's
    // direction: each one arrives later (Spread) and loses energy
    // (Decay, same exponential-falloff form as Beer-Lambert, hop-based
    // rather than distance-based since the engine has no spatial scale).
    // Wobble animates the delay time per tap (via the same noise machinery
    // Deform uses) — that animation, not the static gain/delay alone, is
    // what actually produces a chorus character rather than a fixed comb
    // filter. Shipping as part of v1.0.0.
    // =====================================================================

    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{"chorusEnabled", 1},
        "Chorus",
        false));

    layout.add(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID{"chorusVoices", 1},
        "Chorus Voices",
        2, kChorusMaxVoices,
        2));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"chorusSpread", 1},
        "Chorus Spread",
        juce::NormalisableRange<float>(5.0f, 40.0f, 0.1f),
        15.0f,
        "ms"));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"chorusDecay", 1},
        "Chorus Decay",
        juce::NormalisableRange<float>(0.0f, 0.9f, 0.01f),
        0.4f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"chorusWobble", 1},
        "Chorus Wobble",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.4f));

    return layout;
}

ElementsAudioProcessor::ElementsAudioProcessor()
    : AudioProcessor (BusesProperties()
                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createParameterLayout())
{
}

ElementsAudioProcessor::~ElementsAudioProcessor()
{
}

// ==============================================================================
// PLUGIN INFO
// ==============================================================================

const juce::String ElementsAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool ElementsAudioProcessor::acceptsMidi() const
{
    return true;  // Somos un sintetizador, necesitamos MIDI
}

bool ElementsAudioProcessor::producesMidi() const
{
    return false;
}

bool ElementsAudioProcessor::isMidiEffect() const
{
    return false;
}

double ElementsAudioProcessor::getTailLengthSeconds() const
{
    // Retorna el tiempo de release máximo para que el host no corte el audio
    return 5.0;  // 5 segundos de cola máxima
}

// ==============================================================================
// PROGRAMS (PRESETS)
// ==============================================================================

int ElementsAudioProcessor::getNumPrograms()
{
    return 1;  // Por ahora solo un programa (sin presets)
}

int ElementsAudioProcessor::getCurrentProgram()
{
    return 0;
}

void ElementsAudioProcessor::setCurrentProgram (int index)
{
    juce::ignoreUnused (index);
}

const juce::String ElementsAudioProcessor::getProgramName (int index)
{
    juce::ignoreUnused (index);
    return {};
}

void ElementsAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

// ==============================================================================
// AUDIO PROCESSING
// ==============================================================================

void ElementsAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    // Preparar el motor de síntesis
    synth.prepareToPlay(sampleRate, samplesPerBlock);

    // Chorus delay line: sized for the worst case (max voices * max spread,
    // plus wobble headroom so the modulated read never runs past what's
    // been written), rounded up with a small safety margin.
    int maxDelaySamples = static_cast<int>(std::ceil(
        (kChorusMaxSpreadMs * kChorusMaxVoices + kChorusModRangeMs) * 0.001 * sampleRate)) + 8;
    chorusDelayLine.assign(static_cast<size_t>(maxDelaySamples), 0.0f);
    chorusWritePos = 0;
    chorusActiveSmoothed = 0.0f;
    chorusTapPresence.fill(0.0f);
    chorusSpreadSmoothed = apvts.getRawParameterValue("chorusSpread")->load();
    chorusWobbleSmoothed = apvts.getRawParameterValue("chorusWobble")->load();
    chorusDecaySmoothed  = apvts.getRawParameterValue("chorusDecay")->load();
}

void ElementsAudioProcessor::releaseResources()
{
    synth.releaseResources();
}

bool ElementsAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // Soportamos mono y stereo
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    return true;
}

/**
 * processBlock - El corazón del plugin
 *
 * Esta función es llamada por el host (DAW) repetidamente para generar audio.
 * Típicamente se llama 44100/512 ≈ 86 veces por segundo.
 *
 * @param buffer      Buffer de audio a llenar con samples
 * @param midiMessages  Mensajes MIDI recibidos durante este bloque
 */
void ElementsAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                           juce::MidiBuffer& midiMessages)
{
    /**
     * ScopedNoDenormals evita números "denormales" que causan
     * alto uso de CPU en algunos procesadores.
     *
     * Números denormales son valores muy pequeños (cercanos a cero)
     * que el CPU procesa muy lentamente.
     */
    juce::ScopedNoDenormals noDenormals;

    auto numSamples = buffer.getNumSamples();
    auto numChannels = buffer.getNumChannels();

    // Limpiar el buffer (empezamos desde silencio)
    buffer.clear();

    // =========================================================================
    // PROCESAR MIDI
    // =========================================================================

    /**
     * Iteramos sobre todos los mensajes MIDI en este bloque.
     *
     * MidiBuffer contiene mensajes con timestamp (posición en samples).
     * Esto permite precisión sample-accurate, pero por simplicidad
     * procesamos todos los mensajes al inicio del bloque.
     */
    for (const auto metadata : midiMessages)
    {
        auto message = metadata.getMessage();

        if (message.isNoteOn())
        {
            // Nota presionada
            int noteNumber = message.getNoteNumber();
            float velocity = message.getFloatVelocity();  // 0.0 - 1.0

            synth.noteOn(noteNumber, velocity);
        }
        else if (message.isNoteOff())
        {
            // Nota liberada
            int noteNumber = message.getNoteNumber();
            synth.noteOff(noteNumber);
        }
        else if (message.isAllNotesOff() || message.isAllSoundOff())
        {
            // Panic - apagar todo
            synth.allNotesOff();
        }
        // Podríamos manejar más mensajes: pitch bend, mod wheel, etc.
    }

    // =========================================================================
    // SYNC AUTOMATABLE PARAMETERS → SYNTH ENGINE
    // =========================================================================

    synth.setTranspose(static_cast<int>(apvts.getRawParameterValue("transpose")->load()));

    synth.setFilterCutoff(apvts.getRawParameterValue("filterCutoff")->load());
    synth.setFilterResonance(apvts.getRawParameterValue("filterResonance")->load());
    synth.setFilterType(static_cast<FilterType>(
        apvts.getRawParameterValue("filterType")->load()));

    // Filter envelope
    synth.setFilterAttack(apvts.getRawParameterValue("filterAttack")->load());
    synth.setFilterDecay(apvts.getRawParameterValue("filterDecay")->load());
    synth.setFilterSustain(apvts.getRawParameterValue("filterSustain")->load());
    synth.setFilterRelease(apvts.getRawParameterValue("filterRelease")->load());
    synth.setFilterEnvAmount(apvts.getRawParameterValue("filterEnvAmount")->load());

    // Amp envelope
    synth.setAttack(apvts.getRawParameterValue("ampAttack")->load());
    synth.setDecay(apvts.getRawParameterValue("ampDecay")->load());
    synth.setSustain(apvts.getRawParameterValue("ampSustain")->load());
    synth.setRelease(apvts.getRawParameterValue("ampRelease")->load());

    // Rotation: only update synth when APVTS values actually change
    {
        float newRotX = apvts.getRawParameterValue("rotationX")->load();
        float newRotY = apvts.getRawParameterValue("rotationY")->load();
        float newRotZ = apvts.getRawParameterValue("rotationZ")->load();

        if (newRotX != lastRotX || newRotY != lastRotY || newRotZ != lastRotZ)
        {
            lastRotX = newRotX;
            lastRotY = newRotY;
            lastRotZ = newRotZ;
            synth.setObjectRotation(newRotX, newRotY, newRotZ);
        }
    }

    // Thickness: only update synth when APVTS value actually changes
    {
        float newThickness = apvts.getRawParameterValue("thickness")->load();
        if (newThickness != lastThickness)
        {
            lastThickness = newThickness;
            synth.setThickness(newThickness);
        }
    }

    // Light intensities: sync from APVTS to synth
    {
        static const char* intensityParamIds[] = {
            "lightIntensityKey", "lightIntensityFill", "lightIntensityRim"
        };
        for (int i = 0; i < 3; ++i)
        {
            float newInt = apvts.getRawParameterValue(intensityParamIds[i])->load();
            if (newInt != lastLightIntensity[i])
            {
                lastLightIntensity[i] = newInt;
                synth.setLightIntensity(i, newInt);
            }
        }
    }

    // Light on/off: sync from APVTS to synth (compared with the synth itself,
    // so a state load or a host automation step is always picked up)
    for (int i = 0; i < 3; ++i)
    {
        bool newEnabled = apvts.getRawParameterValue(lightEnabledParamIds[i])->load() >= 0.5f;
        if (newEnabled != synth.isLightEnabled(i))
            synth.setLightEnabled(i, newEnabled);
    }

    // Envelope mode
    {
        int newMode = static_cast<int>(apvts.getRawParameterValue("envMode")->load());
        if (newMode != lastEnvMode)
        {
            lastEnvMode = newMode;
            synth.setEnvelopeMode(newMode);
        }
    }

    // Deform / Wavefolding
    {
        float newDeformAmt = apvts.getRawParameterValue("deformAmount")->load();
        if (std::abs(newDeformAmt - lastDeformAmount) > 0.001f)
        {
            lastDeformAmount = newDeformAmt;
            synth.setDeformAmount(newDeformAmt);
        }

        float newDeformFreq = apvts.getRawParameterValue("deformFrequency")->load();
        if (std::abs(newDeformFreq - lastDeformFrequency) > 0.01f)
        {
            lastDeformFrequency = newDeformFreq;
            synth.setDeformFrequency(newDeformFreq);
        }

        int newNoiseType = static_cast<int>(apvts.getRawParameterValue("deformNoiseType")->load());
        if (newNoiseType != lastDeformNoiseType)
        {
            lastDeformNoiseType = newNoiseType;
            synth.setDeformNoiseType(newNoiseType);
        }

        float newDeformRate = apvts.getRawParameterValue("deformRate")->load();
        if (std::abs(newDeformRate - lastDeformRate) > 0.01f)
        {
            lastDeformRate = newDeformRate;
            synth.setDeformRate(newDeformRate);
        }
    }

    // Volume
    {
        float newVolume = apvts.getRawParameterValue("volume")->load();
        if (std::abs(newVolume - lastVolume) > 0.001f)
        {
            lastVolume = newVolume;
            synth.setVolume(newVolume);
        }
    }

    // Dual-oscillator material mixing
    {
        // materialA and materialB are set directly via setMaterial/setMaterialB
        // (not read from APVTS) — see getStateInformation/setStateInformation.

        // Blend Mode
        int mode = apvts.getRawParameterValue("blendMode")->load();
        if (mode != lastBlendMode)
        {
            synth.setBlendMode(mode);
            lastBlendMode = mode;
        }

        // Mix Amount (smooth parameter, no caching - allows smooth automation)
        synth.setMixAmount(apvts.getRawParameterValue("mixAmount")->load());

        // AM Depth
        float depth = apvts.getRawParameterValue("amDepth")->load();
        if (std::abs(depth - lastAmDepth) > 0.01f)
        {
            synth.setAMDepth(depth);
            lastAmDepth = depth;
        }

        // Osc B Detune
        float detune = apvts.getRawParameterValue("oscBDetune")->load();
        if (std::abs(detune - lastOscBDetune) > 0.1f)
        {
            synth.setOscBDetune(detune);
            lastOscBDetune = detune;
        }
    }

    // =========================================================================
    // GENERAR AUDIO
    // =========================================================================

    // El synth genera audio mono, lo copiamos a todos los canales después
    auto* channelData = buffer.getWritePointer(0);

    // Generar samples
    synth.processBlock(channelData, numSamples);

    // =========================================================================
    // COPIAR A STEREO (si hay más de un canal) + CHORUS
    // =========================================================================

    // Always run Chorus processing — never hard-branch between an "on" and
    // "off" code path (mirrors SynthEngine's filterEnabledMix pattern).
    // processChorus() internally crossfades the wet contribution toward
    // chorusEnabled's target, so toggling it (or changing Voices) fades
    // smoothly instead of stepping. It writes channel 0 (and channel 1, if
    // stereo) itself, reading the mono dry signal from channel 0 first.
    processChorus(buffer, numSamples);
}

// ==============================================================================
// CHORUS
//
// Models up to kChorusMaxVoices total copies of the object (dry signal
// counts as one) receding along a light's direction: each copy arrives
// later (Spread) and quieter (Decay, an
// exponential per-hop falloff — same mathematical form as Beer-Lambert,
// but hop-based rather than distance-based since the engine has no spatial
// scale to compute a real distance from). The delay time for each copy is
// animated (Wobble) using the same simplex-noise machinery the Deformer
// uses elsewhere — a static delay+gain sum alone would just be a fixed comb
// filter, not a chorus; the movement is what gives it life.
//
// Single shared mono delay line, read independently by L and R at different
// noise phases, so a genuinely mono source produces real stereo width
// rather than an identical comb filter duplicated to both ears.
// ==============================================================================
void ElementsAudioProcessor::processChorus(juce::AudioBuffer<float>& buffer, int numSamples)
{
    const int numChannels = buffer.getNumChannels();
    const int lineSize = static_cast<int>(chorusDelayLine.size());
    if (lineSize == 0)
        return;

    const int   voices   = juce::jlimit(0, kChorusMaxVoices,
                                static_cast<int>(apvts.getRawParameterValue("chorusVoices")->load()));
    const int   trailTapsTarget = voices - 1;  // "Voices" counts the dry signal too

    const float sr = static_cast<float>(getSampleRate());
    float smoothCoeff = 1.0f - std::exp(-static_cast<float>(numSamples) / (0.03f * sr));

    // Spread/Wobble feed directly into the delay-line read position, so even
    // a smoothed but block-stepped value still jumps once per block (~86
    // times/sec at typical buffer sizes) — audible as clicking during a
    // drag. Interpolate per SAMPLE across the block (start->end), same
    // pattern SynthEngine.cpp uses for spectral amplitude/filter cutoff,
    // rather than holding one smoothed value for the whole block.
    float spreadStart = chorusSpreadSmoothed;
    float wobbleStart = chorusWobbleSmoothed;
    float decayStart  = chorusDecaySmoothed;

    chorusSpreadSmoothed += (apvts.getRawParameterValue("chorusSpread")->load() - chorusSpreadSmoothed) * smoothCoeff;
    chorusWobbleSmoothed += (apvts.getRawParameterValue("chorusWobble")->load() - chorusWobbleSmoothed) * smoothCoeff;
    chorusDecaySmoothed  += (apvts.getRawParameterValue("chorusDecay")->load()  - chorusDecaySmoothed)  * smoothCoeff;

    float spreadEnd = chorusSpreadSmoothed;
    float wobbleEnd = chorusWobbleSmoothed;
    float decayEnd  = chorusDecaySmoothed;

    // Chorus on/off crossfade — never hard-branch between two code paths
    // (mirrors SynthEngine's filterEnabledMix/Target pattern): always
    // compute wet, blend toward 0/1, so toggling Chorus fades instead of
    // cutting the wet tail instantly.
    bool chorusEnabled = apvts.getRawParameterValue("chorusEnabled")->load() > 0.5f;
    float activeStart = chorusActiveSmoothed;
    chorusActiveSmoothed += ((chorusEnabled ? 1.0f : 0.0f) - chorusActiveSmoothed) * smoothCoeff;
    float activeEnd = chorusActiveSmoothed;

    // Per-tap presence crossfade — same reasoning applied to Voices: a tap
    // beyond the current count fades toward 0 rather than vanishing
    // instantly, and a newly-added tap fades in rather than appearing at
    // full gain in one block.
    std::array<float, kChorusMaxVoices - 1> presenceStart = chorusTapPresence;
    for (int v = 1; v <= kChorusMaxVoices - 1; ++v)
    {
        float target = (v <= trailTapsTarget) ? 1.0f : 0.0f;
        chorusTapPresence[static_cast<size_t>(v - 1)] +=
            (target - chorusTapPresence[static_cast<size_t>(v - 1)]) * smoothCoeff;
    }
    std::array<float, kChorusMaxVoices - 1> presenceEnd = chorusTapPresence;

    const float modRangeSamplesAbs = kChorusModRangeMs * 0.001f * sr;

    // Wobble rate: slow enough to read as a chorus "breathe," not a tremolo.
    constexpr float kWobbleHz = 0.15f;
    const double noiseAdvancePerSample = static_cast<double>(kWobbleHz) / sr;

    auto* left  = buffer.getWritePointer(0);
    auto* right = (numChannels > 1) ? buffer.getWritePointer(1) : nullptr;

    auto readDelayLine = [&](float delaySamples) -> float
    {
        delaySamples = juce::jlimit(0.0f, static_cast<float>(lineSize - 2), delaySamples);
        float readPosF = static_cast<float>(chorusWritePos) - delaySamples;
        while (readPosF < 0.0f)
            readPosF += static_cast<float>(lineSize);

        int   idx0 = static_cast<int>(readPosF) % lineSize;
        int   idx1 = (idx0 + 1) % lineSize;
        float frac = readPosF - std::floor(readPosF);
        return chorusDelayLine[static_cast<size_t>(idx0)] * (1.0f - frac)
             + chorusDelayLine[static_cast<size_t>(idx1)] * frac;
    };

    // Always compute every possible tap slot (not just up to the current
    // Voices count) — presence[] mutes the ones that shouldn't be active,
    // fading in/out smoothly instead of a hard cutoff at trailTapsTarget.
    auto computeWetSample = [&](double& noiseTime, float spreadMs, float decay, float wobble,
                                 const std::array<float, kChorusMaxVoices - 1>& presence) -> float
    {
        float wet = 0.0f;
        float gain = 1.0f;
        for (int v = 1; v <= kChorusMaxVoices - 1; ++v)
        {
            // Decay is the fraction of energy LOST per hop (Beer-Lambert-style
            // absorption), not retained — so high Decay = dimmer/quieter copies,
            // matching what the label implies.
            gain *= (1.0f - decay);

            float baseDelayMs = spreadMs * static_cast<float>(v);
            float baseDelaySamples = baseDelayMs * 0.001f * sr;

            // Cap the wobble excursion at a fraction of this tap's own base
            // delay, so it can never push delaySamples to/past 0 — crossing
            // that clamp boundary is a real discontinuity (a kink in the
            // delay trajectory), not just a level change, and clicks.
            float modRangeSamples = std::min(modRangeSamplesAbs, baseDelaySamples * 0.9f);

            float noise = simplex3D(static_cast<float>(v) * 1.7f,
                                     static_cast<float>(noiseTime), 0.0f);
            float delaySamples = baseDelaySamples + wobble * modRangeSamples * noise;

            wet += gain * presence[static_cast<size_t>(v - 1)] * readDelayLine(delaySamples);
        }
        return wet;
    };

    for (int i = 0; i < numSamples; ++i)
    {
        float t = static_cast<float>(i) / static_cast<float>(numSamples);
        float spreadMsNow = spreadStart + (spreadEnd - spreadStart) * t;
        float wobbleNow   = wobbleStart + (wobbleEnd - wobbleStart) * t;
        float decayNow    = decayStart  + (decayEnd  - decayStart)  * t;
        float activeNow   = activeStart + (activeEnd - activeStart) * t;

        std::array<float, kChorusMaxVoices - 1> presenceNow;
        for (int k = 0; k < kChorusMaxVoices - 1; ++k)
            presenceNow[static_cast<size_t>(k)] = presenceStart[static_cast<size_t>(k)]
                + (presenceEnd[static_cast<size_t>(k)] - presenceStart[static_cast<size_t>(k)]) * t;

        float dry = left[i];

        chorusDelayLine[static_cast<size_t>(chorusWritePos)] = dry;

        float wetL = computeWetSample(chorusNoiseTimeL, spreadMsNow, decayNow, wobbleNow, presenceNow);
        float outL = std::tanh(dry + wetL * activeNow);
        left[i] = outL;

        if (right != nullptr)
        {
            float wetR = computeWetSample(chorusNoiseTimeR, spreadMsNow, decayNow, wobbleNow, presenceNow);
            right[i] = std::tanh(dry + wetR * activeNow);
        }

        chorusWritePos = (chorusWritePos + 1) % lineSize;
        chorusNoiseTimeL += noiseAdvancePerSample;
        chorusNoiseTimeR += noiseAdvancePerSample;
    }
}

// ==============================================================================
// EDITOR
// ==============================================================================

juce::AudioProcessorEditor* ElementsAudioProcessor::createEditor()
{
    return new ElementsAudioProcessorEditor (*this);
}

bool ElementsAudioProcessor::hasEditor() const
{
    return true;
}

// ==============================================================================
// STATE (SAVE / LOAD)
// ==============================================================================

/**
 * getStateInformation - Guardar estado del plugin
 *
 * Llamado cuando el usuario guarda el proyecto en el DAW.
 * Debemos serializar todos los parámetros a un bloque de memoria.
 */
void ElementsAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // Crear un objeto XML para guardar el estado
    auto state = std::make_unique<juce::XmlElement>("ElementsState");

    // Guardar parámetros manuales (stored directly from synth, not via APVTS,
    // because their combos call synth setters directly rather than through APVTS)
    state->setAttribute("material",   synth.getMaterial());
    state->setAttribute("materialB",  synth.getMaterialB());
    state->setAttribute("blendMode",  synth.getBlendMode());
    state->setAttribute("geometry",   static_cast<int>(synth.getGeometry()));

    // Guardar estado de luces (enabled + source)
    for (int i = 0; i < 3; ++i)
    {
        state->setAttribute("lightEnabled" + juce::String(i), isLightEnabled(i));  // kept for builds before v1.0.2
        state->setAttribute("lightSource" + juce::String(i), synth.getLightSource(i));
    }

    // Guardar parámetros APVTS (filter cutoff, resonance, type)
    auto apvtsState = apvts.copyState();
    auto apvtsXml = apvtsState.createXml();
    if (apvtsXml != nullptr)
        state->addChildElement(apvtsXml.release());

    // Convertir XML a datos binarios
    copyXmlToBinary(*state, destData);
}

/**
 * setStateInformation - Restaurar estado del plugin
 *
 * Llamado cuando el usuario abre un proyecto guardado.
 * Debemos deserializar los parámetros desde el bloque de memoria.
 */
void ElementsAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // Convertir datos binarios a XML
    auto state = getXmlFromBinary(data, sizeInBytes);

    if (state != nullptr && state->hasTagName("ElementsState"))
    {
        // Restaurar parámetros manuales (material, geometry, blendMode — not in APVTS)
        synth.setMaterial(state->getIntAttribute("material", 0));
        synth.setMaterialB(state->getIntAttribute("materialB", 0));
        synth.setBlendMode(state->getIntAttribute("blendMode", 0));
        lastBlendMode = synth.getBlendMode();
        synth.setGeometry(static_cast<Geometry>(state->getIntAttribute("geometry", 0)));

        // Restaurar fuente de luces (source; on/off is an APVTS parameter, below)
        for (int i = 0; i < 3; ++i)
            synth.setLightSource(i, state->getIntAttribute("lightSource" + juce::String(i), i));

        // Restaurar parámetros APVTS
        auto* apvtsXml = state->getChildByName(apvts.state.getType());
        if (apvtsXml != nullptr)
            apvts.replaceState(juce::ValueTree::fromXml(*apvtsXml));

        // Migration: projects and presets saved before v1.0.2 (all factory presets
        // included) have light on/off only as lightEnabled0/1/2 attributes. Use the
        // attribute whenever the APVTS block has no value for that light, so a state
        // can never inherit the previous preset's lights.
        for (int i = 0; i < 3; ++i)
        {
            bool inApvts = false;
            if (apvtsXml != nullptr)
                for (auto* param : apvtsXml->getChildIterator())
                    if (param->getStringAttribute("id") == lightEnabledParamIds[i])
                        inApvts = true;

            if (! inApvts)
                setLightEnabled(i, state->getBoolAttribute("lightEnabled" + juce::String(i), i == 0));
        }

        // Migration: old projects stored rotation as XML attributes (not in APVTS)
        if (state->hasAttribute("rotationX"))
        {
            auto* px = apvts.getParameter("rotationX");
            auto* py = apvts.getParameter("rotationY");
            auto* pz = apvts.getParameter("rotationZ");
            px->setValueNotifyingHost(px->convertTo0to1(static_cast<float>(state->getDoubleAttribute("rotationX", 0.0))));
            py->setValueNotifyingHost(py->convertTo0to1(static_cast<float>(state->getDoubleAttribute("rotationY", 0.0))));
            pz->setValueNotifyingHost(pz->convertTo0to1(static_cast<float>(state->getDoubleAttribute("rotationZ", 0.0))));
        }

        // Migration: old projects stored volume as XML attribute (not in APVTS)
        if (state->hasAttribute("volume"))
        {
            auto* pv = apvts.getParameter("volume");
            pv->setValueNotifyingHost(pv->convertTo0to1(static_cast<float>(state->getDoubleAttribute("volume", 0.95))));
        }
    }
}

// ==============================================================================
// PLUGIN INSTANTIATION
// ==============================================================================

/**
 * createPluginFilter - Factory function
 *
 * JUCE llama a esta función para crear una instancia del plugin.
 * Es el "punto de entrada" del plugin.
 */
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ElementsAudioProcessor();
}
