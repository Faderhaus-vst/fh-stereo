#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "Svf.h"

/** DSP von FH Stereo: Breite, Mitte/Seite-Pegel, Bass-Mono. Ohne Latenz, alle Änderungen geglättet.
    Mitte = (L+R)/2, Seite = (L-R)/2. Bass-Mono filtert die Seite mit einem Hochpass (24 dB/Okt), die Mitte bleibt unberührt. */
class StereoDsp
{
public:
    static constexpr float bassMonoOffHz = 10.0f;   // am Anschlag links: Bass-Mono aus

    struct Settings
    {
        float width = 1.0f;          // 0 (mono) .. 2 (200 %)
        float midDb = 0.0f;          // -24 .. +12 dB
        float sideDb = 0.0f;         // -24 .. +12 dB
        float bassMonoHz = bassMonoOffHz;   // <= bassMonoOffHz: aus, sonst 20..500 Hz
        float pan = 0.0f;            // -1 links .. 0 Mitte .. +1 rechts (Balance, Mitte = beide voll)
    };

    void prepare (double sampleRate, int maxBlockSize, int numChannels);
    void reset();

    /** Verarbeitet den Block an Ort und Stelle (Mono: nur der Mitte-Pegel wirkt). */
    void process (juce::AudioBuffer<float>&, const Settings&);

private:
    double sampleRate = 44100.0;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> midGain { 1.0f }, bassHz { 100.0f };
    juce::SmoothedValue<float> sideGain { 1.0f }, bassAmount { 0.0f }, panL { 1.0f }, panR { 1.0f };
    Svf highpass[2];
};
