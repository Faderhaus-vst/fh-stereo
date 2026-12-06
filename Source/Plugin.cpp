#include "PbPlugin.h"
#include "StereoDsp.h"

using namespace juce;

/** FH Stereo: Breite, Mitte/Seite-Pegel, Bass-Mono. */
class StereoProcessor : public pb::Processor
{
public:
    StereoProcessor() : pb::Processor (createLayout()) {}

    static pb::Layout createLayout()
    {
        pb::Layout layout;
        layout.add (pb::floatParam ("width", "param.width", 0.0f, 200.0f, 100.0f, "%", 100.0f, 0));
        layout.add (pb::dbParam ("mid", "param.mid", -24.0f, 12.0f, 0.0f));
        layout.add (pb::dbParam ("side", "param.side", -24.0f, 12.0f, 0.0f));

        // Bass-Mono: am linken Anschlag aus, sonst Trennfrequenz (darunter wird die Seite entfernt)
        NormalisableRange<float> range (StereoDsp::bassMonoOffHz, 500.0f);
        range.setSkewForCentre (100.0f);
        layout.add (std::make_unique<pb::Translated<AudioParameterFloat>> (
            ParameterID { "bassMono", 1 }, "param.bassMono", range, StereoDsp::bassMonoOffHz,
            AudioParameterFloatAttributes()
                .withLabel ("Hz")
                .withStringFromValueFunction ([] (float v, int)
                {
                    return v <= StereoDsp::bassMonoOffHz + 0.01f ? pb::tr ("kit.off") : String (roundToInt (jmax (20.0f, v))) + " Hz";
                })
                .withValueFromStringFunction ([] (const String& t)
                {
                    const auto text = t.trim();
                    const bool off = text.startsWithIgnoreCase (pb::i18n::lookup ("kit.off", pb::Language::english))
                                  || text.startsWithIgnoreCase (pb::i18n::lookup ("kit.off", pb::Language::german));
                    return off ? StereoDsp::bassMonoOffHz : text.getFloatValue();
                })));
        // ab 1.1.0 hinten angehängt
        layout.add (pb::panParam ("pan", "param.pan"));
        return layout;
    }

    StringArray getEditorParameters() const override { return { "width", "mid", "side", "bassMono", "pan" }; }
    Point<int> getEditorSize() const override { return { 620, 230 }; }

    /** Schema 6.8: Mitte und Seite sind Pegel (Fader). */
    pb::ControlStyle getControlStyle (const String& id) const override
    {
        pb::ControlStyle s;
        if (id == "mid" || id == "side")
            s.widget = pb::Widget::fader;
        return s;
    }

    std::vector<pb::Preset> getFactoryPresets() const override
    {
        return {
            { "Breite", "Etwas breiter",          { { "width", 130 }, { "bassMono", 100 } } },
            { "Breite", "Breit",                  { { "width", 160 }, { "bassMono", 150 } } },
            { "Breite", "Ultrabreit",             { { "width", 200 }, { "bassMono", 200 }, { "mid", -2 } } },

            { "Mono", "Bass mono",                { { "bassMono", 120 } } },
            { "Mono", "Etwas schmaler",           { { "width", 70 } } },
            { "Mono", "Mono",                     { { "width", 0 } } },
            { "Mono", "Nur Seiten",               { { "mid", -24 }, { "side", 6 } } },

            { "Master", "Master sauber",          { { "width", 110 }, { "bassMono", 80 } } },

            { "Pan", "Halb links",                { { "pan", -50 } } },
            { "Pan", "Halb rechts",               { { "pan", 50 } } },
        };
    }

    void prepareDsp (double newSampleRate, int maxBlockSize, int numChannels) override
    {
        dsp.prepare (newSampleRate, maxBlockSize, numChannels);
    }

    void resetDsp() override { dsp.reset(); }

    void processDsp (AudioBuffer<float>& buffer) override
    {
        StereoDsp::Settings s;
        s.width = param ("width") / 100.0f;
        s.midDb = param ("mid");
        s.sideDb = param ("side");
        s.bassMonoHz = param ("bassMono");
        s.pan = param ("pan") / 100.0f;
        dsp.process (buffer, s);
    }

private:
    StereoDsp dsp;
};

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new StereoProcessor(); }
