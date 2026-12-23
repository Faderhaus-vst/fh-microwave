// FH Microwave: Wörterbuch Englisch/Deutsch (Schlüssel, Englisch, Deutsch). Anleitung: Kit, I18N.md.
// Die Beschriftungen auf den Geräten (Moduse, Reglernamen, Statuszeile) sind Gestaltung und bleiben englisch.
// Preset-Namen: Schlüssel = bisheriger Name (Presets.cpp); gespeichert wird nur die Programmnummer.
#include "PbI18n.h"

const pb::i18n::Table& pb::i18n::pluginStrings()
{
    static const Table table {
        // Parameter (Host). Fachbegriffe und Gerätenamen bleiben in beiden Sprachen gleich.
        { "param.mode",          "Mode",       "Modus" },
        { "param.preGain",       "Pre Gain",   "Pre Gain" },
        { "param.clipThreshold", "Threshold",  "Threshold" },
        { "param.clipMix",       "Mix",        "Mix" },
        { "param.clipOutput",    "Output",     "Output" },
        { "param.clipCurve",     "Curve",      "Kurve" },
        { "param.fdThres",       "Thres",      "Thres" },
        { "param.fdMix",         "Mix",        "Mix" },
        { "param.fdPost",        "Post",       "Post" },
        { "param.fdType",        "Type",       "Typ" },
        { "param.taHeat",        "Heat",       "Heat" },
        { "param.taBias",        "Bias",       "Bias" },
        { "param.taTone",        "Tone",       "Tone" },
        { "param.taClass",       "Class",      "Klasse" },
        { "param.tcDetail",      "Detail",     "Detail" },
        { "param.tcLowCut",      "Low Cut",    "Low Cut" },
        { "param.tcSub",         "Sub",        "Sub" },
        { "param.tcCurve",       "Curve",      "Kurve" },
        { "param.boDetail",      "Detail",     "Detail" },
        { "param.boLowCut",      "Low Cut",    "Low Cut" },
        { "param.boCrush",       "Crush",      "Crush" },
        { "param.boCurve",       "Curve",      "Kurve" },
        { "param.wfFold",        "Fold",       "Fold" },
        { "param.wfSquash",      "Squash",     "Squash" },
        { "param.wfKick",        "Kick",       "Kick" },
        { "param.wfShape",       "Shape",      "Form" },

        // Gerät
        { "label.mode",          "MODE {0} / 6",     "MODUS {0} / 6" },
        { "title.prevMode",      "Previous mode",    "Vorheriger Modus" },
        { "title.nextMode",      "Next mode",        "Nächster Modus" },
        { "title.switch",        "Switch",           "Schalter" },
        { "title.preset",        "Preset",           "Preset" },

        // Werks-Presets: Name im Menü und beim Host
        { "Auftauen",            "Defrost",          "Auftauen" },
        { "Aufwaermen",          "Reheat",           "Aufwärmen" },
        { "Verkohlt",            "Charred",          "Verkohlt" },
        { "Aufbacken",           "Crisp Up",         "Aufbacken" },
        { "Schnellstufe",        "Quick Heat",       "Schnellstufe" },
        { "Grillfunktion",       "Grill Mode",       "Grillfunktion" },
        { "Vorheizen",           "Preheat",          "Vorheizen" },
        { "Umluft",              "Convection",       "Umluft" },
        { "Oberhitze",           "Top Heat",         "Oberhitze" },
        { "Warmhalten",          "Keep Warm",        "Warmhalten" },
        { "Kruste",              "Crust",            "Kruste" },
        { "Kerntemperatur",      "Core Temperature", "Kerntemperatur" },
        { "Spannungsabfall",     "Brownout",         "Spannungsabfall" },
        { "Sicherung raus",      "Blown Fuse",       "Sicherung raus" },
        { "Kurzschluss",         "Short Circuit",    "Kurzschluss" },
        { "Backpapier",          "Baking Paper",     "Backpapier" },
        { "Popcorn",             "Popcorn",          "Popcorn" },
        { "Alufolie",            "Tin Foil",         "Alufolie" },
        { "Kartoffelstampfer",   "Potato Masher",    "Kartoffelstampfer" },
        { "Essigsaeure",         "Vinegar",          "Essigsäure" },
        { "Rauchmelder",         "Smoke Alarm",      "Rauchmelder" },

        // Werks-Presets: Kurzname im Display (Nummer des Presets), höchstens 11 Zeichen
        { "display.01",          "DEFROST",          "AUFTAUEN" },
        { "display.02",          "REHEAT",           "AUFWÄRMEN" },
        { "display.03",          "CHARRED",          "VERKOHLT" },
        { "display.04",          "CRISP UP",         "AUFBACKEN" },
        { "display.05",          "QUICK",            "SCHNELL" },
        { "display.06",          "GRILL",            "GRILL" },
        { "display.07",          "PREHEAT",          "VORHEIZEN" },
        { "display.08",          "CONVECTION",       "UMLUFT" },
        { "display.09",          "TOP HEAT",         "OBERHITZE" },
        { "display.10",          "KEEP WARM",        "WARMHALTEN" },
        { "display.11",          "CRUST",            "KRUSTE" },
        { "display.12",          "CORE TEMP",        "KERNTEMP" },
        { "display.13",          "BROWNOUT",         "SPANNUNG" },
        { "display.14",          "BLOWN FUSE",       "SICHERUNG" },
        { "display.15",          "SHORTED",          "KURZSCHLUSS" },
        { "display.16",          "BAKE PAPER",       "BACKPAPIER" },
        { "display.17",          "POPCORN",          "POPCORN" },
        { "display.18",          "TIN FOIL",         "ALUFOLIE" },
        { "display.19",          "MASHER",           "STAMPFER" },
        { "display.20",          "VINEGAR",          "ESSIG" },
        { "display.21",          "SMOKE ALARM",      "RAUCHMELDER" },
    };
    return table;
}
