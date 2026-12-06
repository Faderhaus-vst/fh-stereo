#include "StereoDsp.h"

namespace
{
    // Butterworth 4. Ordnung = zwei Stufen mit diesen Güten
    constexpr double q1 = 0.54119610014619698, q2 = 1.3065629648763766;
}

void StereoDsp::prepare (double sr, int, int)
{
    sampleRate = sr;
    midGain.reset (sr, 0.02);
    sideGain.reset (sr, 0.02);
    bassAmount.reset (sr, 0.03);
    bassHz.reset (sr, 0.03);
    panL.reset (sr, 0.02);
    panR.reset (sr, 0.02);
    reset();
}

void StereoDsp::reset()
{
    midGain.setCurrentAndTargetValue (midGain.getTargetValue());
    bassHz.setCurrentAndTargetValue (bassHz.getTargetValue());
    sideGain.setCurrentAndTargetValue (sideGain.getTargetValue());
    bassAmount.setCurrentAndTargetValue (bassAmount.getTargetValue());
    panL.setCurrentAndTargetValue (panL.getTargetValue());
    panR.setCurrentAndTargetValue (panR.getTargetValue());
    for (auto& f : highpass)
        f.reset();
    highpass[0].set (Svf::Mode::highpass, bassHz.getCurrentValue(), q1, 0.0, sampleRate);
    highpass[1].set (Svf::Mode::highpass, bassHz.getCurrentValue(), q2, 0.0, sampleRate);
}

void StereoDsp::process (juce::AudioBuffer<float>& buffer, const Settings& s)
{
    const bool bassOn = s.bassMonoHz > bassMonoOffHz + 0.01f;
    midGain.setTargetValue (juce::Decibels::decibelsToGain (s.midDb, -100.0f));
    sideGain.setTargetValue (juce::jlimit (0.0f, 2.0f, s.width) * juce::Decibels::decibelsToGain (s.sideDb, -100.0f));
    bassAmount.setTargetValue (bassOn ? 1.0f : 0.0f);
    const float pan = juce::jlimit (-1.0f, 1.0f, s.pan);
    panL.setTargetValue (juce::jmin (1.0f, 1.0f - pan));
    panR.setTargetValue (juce::jmin (1.0f, 1.0f + pan));
    if (bassOn)
        bassHz.setTargetValue (juce::jlimit (20.0f, 500.0f, s.bassMonoHz));

    const int n = buffer.getNumSamples();

    if (buffer.getNumChannels() == 1)
    {
        auto* x = buffer.getWritePointer (0);
        for (int i = 0; i < n; ++i)
            x[i] *= midGain.getNextValue();
        sideGain.skip (n);
        bassAmount.skip (n);
        bassHz.skip (n);
        panL.skip (n);
        panR.skip (n);
        return;
    }

    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getWritePointer (1);

    for (int i = 0; i < n; ++i)
    {
        if (bassHz.isSmoothing())
        {
            const double hz = bassHz.getNextValue();
            highpass[0].set (Svf::Mode::highpass, hz, q1, 0.0, sampleRate);
            highpass[1].set (Svf::Mode::highpass, hz, q2, 0.0, sampleRate);
        }

        const float mid = 0.5f * (l[i] + r[i]);
        float side = 0.5f * (l[i] - r[i]);

        // Filter laufen immer mit, damit das Zuschalten ohne Einschwingen geht
        const float filtered = highpass[1].process (highpass[0].process (side));
        side += bassAmount.getNextValue() * (filtered - side);

        const float m = mid * midGain.getNextValue();
        const float sd = side * sideGain.getNextValue();
        l[i] = (m + sd) * panL.getNextValue();
        r[i] = (m - sd) * panR.getNextValue();
    }
}
