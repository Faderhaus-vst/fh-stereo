// Messprogramm für FH Stereo - läuft im Release-CI, Release nur wenn alles grün ist.
#include "StereoDsp.h"
#include "PbTest.h"

using namespace pbtest;

namespace
{
    constexpr double sr = 48000.0;

    /** Stereo-Sinus: L = a*sin, R = sign*a*sin (sign -1 = reine Seite, +1 = reine Mitte). */
    Buffer stereoSine (double hz, double seconds, float a, float sign)
    {
        auto b = sine (hz, seconds, sr, a);
        b.applyGain (1, 0, b.getNumSamples(), sign);
        return b;
    }

    float maxChannelDiff (const Buffer& b, int start)
    {
        float d = 0.0f;
        for (int i = start; i < b.getNumSamples(); ++i)
            d = juce::jmax (d, std::abs (b.getSample (0, i) - b.getSample (1, i)));
        return d;
    }
}

int main()
{
    Report r ("FH Stereo");

    // Grundstellung: unverändert, Latenz 0
    {
        StereoDsp dsp;
        dsp.prepare (sr, 512, 2);
        auto x = noise (0.5, sr, 0.5f, 2, 7);
        const auto original = x;
        dsp.process (x, {});
        float diff = 0.0f;
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < x.getNumSamples(); ++i)
                diff = juce::jmax (diff, std::abs (x.getSample (ch, i) - original.getSample (ch, i)));
        r.check (diff < 1.0e-6f, "Grundstellung: Signal unverändert (Abweichung " + fmt (diff, 7) + ")");

        StereoDsp d2;
        d2.prepare (sr, 512, 2);
        auto imp = impulse (1024, 100);
        imp.setSample (1, 100, 0.0f);   // nur links: Mitte und Seite
        d2.process (imp, {});
        r.check (indexOfPeak (imp, 0) == 100 && near (imp.getSample (0, 100), 1.0f, 1.0e-6f), "Latenz 0 Samples");
    }

    // Breite 0 % = mono
    {
        StereoDsp dsp;
        dsp.prepare (sr, 512, 2);
        dsp.reset();
        StereoDsp::Settings s;
        s.width = 0.0f;
        auto x = noise (1.0, sr, 0.5f, 2, 3);
        dsp.process (x, s);
        const auto d = maxChannelDiff (x, 4800);
        r.check (d < 1.0e-5f, "Breite 0 %: beide Kanäle gleich (Abweichung " + fmt (d, 6) + ")");
    }

    // Breite 200 %: Seite +6 dB, Mitte unverändert
    {
        StereoDsp dsp;
        dsp.prepare (sr, 512, 2);
        StereoDsp::Settings s;
        s.width = 2.0f;
        auto side = stereoSine (1000.0, 1.0, 0.25f, -1.0f);
        dsp.process (side, s);
        const auto sideLevel = peakDb (side, 24000, 12000);
        r.check (near (sideLevel, toDb (0.5f), 0.05f), "Breite 200 %: Seite " + fmt (sideLevel) + " dB (soll " + fmt (toDb (0.5f)) + ")");

        StereoDsp d2;
        d2.prepare (sr, 512, 2);
        auto mid = stereoSine (1000.0, 1.0, 0.25f, 1.0f);
        d2.process (mid, s);
        r.check (near (peakDb (mid, 24000, 12000), toDb (0.25f), 0.05f), "Breite 200 %: Mitte unverändert");
        r.check (maxStep (side) < 0.08f, "Breite einregeln ohne Sprung (größter Schritt " + fmt (maxStep (side), 4) + ")");
    }

    // Mitte -6 dB und Seite +6 dB getrennt
    {
        StereoDsp dsp;
        dsp.prepare (sr, 512, 2);
        StereoDsp::Settings s;
        s.midDb = -6.0f;
        s.sideDb = 6.0f;
        auto mid = stereoSine (1000.0, 1.0, 0.25f, 1.0f);
        dsp.process (mid, s);
        const auto m = peakDb (mid, 24000, 12000);
        r.check (near (m, toDb (0.25f) - 6.0f, 0.05f), "Mitte -6 dB: " + fmt (m) + " dB");

        StereoDsp d2;
        d2.prepare (sr, 512, 2);
        auto side = stereoSine (1000.0, 1.0, 0.25f, -1.0f);
        d2.process (side, s);
        const auto sd = peakDb (side, 24000, 12000);
        r.check (near (sd, toDb (0.25f) + 6.0f, 0.05f), "Seite +6 dB: " + fmt (sd) + " dB");
    }

    // Bass-Mono 150 Hz: Seite bei 40 Hz stark gedämpft, bei 2 kHz unverändert; Mitte bei 40 Hz unverändert
    {
        StereoDsp::Settings s;
        s.bassMonoHz = 150.0f;

        auto run = [&] (double hz, float sign)
        {
            StereoDsp dsp;
            dsp.prepare (sr, 512, 2);
            auto x = stereoSine (hz, 1.0, 0.25f, sign);
            for (int start = 0; start < x.getNumSamples(); start += 512)
            {
                juce::AudioBuffer<float> view (x.getArrayOfWritePointers(), 2, start, juce::jmin (512, x.getNumSamples() - start));
                dsp.process (view, s);
            }
            return std::pair<float, Buffer> (toDb (magnitudeAt (x, hz, sr, 0, 24000, 24000)) - toDb (0.25f), x);
        };

        const auto low = run (40.0, -1.0f).first;
        const auto high = run (2000.0, -1.0f).first;
        auto [midLow, midBuffer] = run (40.0, 1.0f);
        r.check (low < -24.0f, "Bass-Mono 150 Hz: Seite bei 40 Hz " + fmt (low, 1) + " dB (soll < -24)");
        r.check (near (high, 0.0f, 0.2f), "Bass-Mono 150 Hz: Seite bei 2 kHz " + fmt (high) + " dB (soll 0)");
        r.check (near (midLow, 0.0f, 0.05f), "Bass-Mono 150 Hz: Mitte bei 40 Hz " + fmt (midLow) + " dB (soll 0)");
        r.check (maxChannelDiff (midBuffer, 0) < 1.0e-5f, "Bass-Mono: Mitte bleibt in beiden Kanälen gleich");
    }

    // Bass-Mono zu- und abschalten während der Wiedergabe: ohne Sprung
    {
        StereoDsp dsp;
        dsp.prepare (sr, 512, 2);
        auto x = stereoSine (60.0, 2.0, 0.5f, -1.0f);
        for (int start = 0, block = 0; start < x.getNumSamples(); start += 512, ++block)
        {
            StereoDsp::Settings s;
            s.bassMonoHz = (block / 20) % 2 == 1 ? 300.0f : StereoDsp::bassMonoOffHz;
            s.width = (block / 15) % 2 == 1 ? 2.0f : 0.5f;
            juce::AudioBuffer<float> view (x.getArrayOfWritePointers(), 2, start, juce::jmin (512, x.getNumSamples() - start));
            dsp.process (view, s);
        }
        r.check (maxStep (x) < 0.06f && allFinite (x), "Bass-Mono und Breite umschalten ohne Sprung (größter Schritt " + fmt (maxStep (x), 4) + ")");
    }

    // Mono-Bus: nur Mitte-Pegel wirkt
    {
        StereoDsp dsp;
        dsp.prepare (sr, 512, 1);
        StereoDsp::Settings s;
        s.midDb = -6.0f;
        s.width = 2.0f;
        s.bassMonoHz = 200.0f;
        auto x = sine (1000.0, 1.0, sr, 0.5f, 1);
        dsp.process (x, s);
        r.check (near (peakDb (x, 24000, 12000), toDb (0.5f) - 6.0f, 0.05f), "Mono: Mitte -6 dB wirkt");
    }

    // Extremwerte: keine ungültigen Werte; Stille bleibt still
    {
        StereoDsp dsp;
        dsp.prepare (sr, 512, 2);
        StereoDsp::Settings s;
        s.width = 2.0f;
        s.sideDb = 12.0f;
        s.midDb = 12.0f;
        s.bassMonoHz = 500.0f;
        auto x = noise (0.5, sr, 1.0f);
        dsp.process (x, s);
        r.check (allFinite (x), "Extremwerte auf lautes Rauschen: keine ungültigen Werte");

        auto quiet = silence (0.5, sr);
        dsp.process (quiet, s);
        r.check (peak (quiet, 4800) < 1.0e-6f, "Stille bleibt still (nach Ausklingen des Bass-Mono-Filters)");
    }

    // Pan: Balance - ganz rechts links stumm, rechts unverändert; halb links rechts -6 dB; Mitte = Grundstellung
    {
        auto panned = [] (float pan)
        {
            StereoDsp dsp;
            dsp.prepare (sr, 512, 2);
            StereoDsp::Settings s;
            s.pan = pan;
            dsp.process (*std::make_unique<Buffer> (2, 16), s);   // Glättung auf den Zielwert einschwingen lassen
            dsp.reset();
            auto x = noise (0.5, sr, 0.5f, 2, 7);
            const auto original = x;
            dsp.process (x, s);
            return std::pair { rmsDb (x, 0, -1, 0) - rmsDb (original, 0, -1, 0), rmsDb (x, 0, -1, 1) - rmsDb (original, 0, -1, 1) };
        };
        const auto right = panned (1.0f), halfLeft = panned (-0.5f), centre = panned (0.0f);
        r.check (right.first < -100.0f && std::abs (right.second) < 0.01f, "Pan 100 R: links stumm, rechts " + fmt (right.second, 2) + " dB");
        r.check (std::abs (halfLeft.first) < 0.01f && near (halfLeft.second, -6.02f, 0.05f), "Pan 50 L: rechts " + fmt (halfLeft.second, 2) + " dB");
        r.check (std::abs (centre.first) < 0.01f && std::abs (centre.second) < 0.01f, "Pan Mitte: beide unverändert (Pegel gleich)");
    }

    return r.finish();
}
