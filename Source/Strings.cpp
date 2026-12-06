// FH Stereo: Wörterbuch Englisch/Deutsch (Schlüssel, Englisch, Deutsch). Anleitung: FH Kit\I18N.md.
#include "PbI18n.h"

const pb::i18n::Table& pb::i18n::pluginStrings()
{
    static const Table table {
        { "param.width",        "Width",           "Breite" },
        { "param.mid",          "Mid",             "Mitte" },
        { "param.side",         "Side",            "Seite" },
        { "param.bassMono",     "Bass Mono",       "Bass Mono" },
        { "param.pan",          "Pan",             "Pan" },

        // Werks-Presets (Schlüssel = bisheriger deutscher Name)
        { "Etwas breiter",      "A Bit Wider",     "Etwas breiter" },
        { "Breit",              "Wide",            "Breit" },
        { "Ultrabreit",         "Ultra Wide",      "Ultrabreit" },
        { "Bass mono",          "Mono Bass",       "Bass mono" },
        { "Etwas schmaler",     "A Bit Narrower",  "Etwas schmaler" },
        { "Nur Seiten",         "Sides Only",      "Nur Seiten" },
        { "Master sauber",      "Clean Master",    "Master sauber" },
        { "Halb links",         "Half Left",       "Halb links" },
        { "Halb rechts",        "Half Right",      "Halb rechts" },
    };
    return table;
}
