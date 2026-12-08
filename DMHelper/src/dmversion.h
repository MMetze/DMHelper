#ifndef DMVERSION_H
#define DMVERSION_H

#include <QtGlobal>

namespace DMHelper
{
    const int DMHELPER_MAJOR_VERSION = 3;
    const int DMHELPER_MINOR_VERSION = 11;
    const int DMHELPER_ENGINEERING_VERSION = 1;

    // Bumping major versions of data files results in straight incompatibility
    // and rejection of loading older file versions
    // Minor increases are registered, but not considered incompatible and still loaded

    const int CAMPAIGN_MAJOR_VERSION = 3;
    const int CAMPAIGN_MINOR_VERSION = 1; // 3.1: maps are battles (LegacyMapConverter)

    const int BESTIARY_MAJOR_VERSION = 2;
    const int BESTIARY_MINOR_VERSION = 4;

    const int SPELLBOOK_MAJOR_VERSION = 2;
    const int SPELLBOOK_MINOR_VERSION = 0;

    const int QUICKREF_MAJOR_VERSION = 1;
    const int QUICKREF_MINOR_VERSION = 0;
}

#endif // DMVERSION_H
