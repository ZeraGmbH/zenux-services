#ifndef MTXXXS2SETTINGSBASE_H
#define MTXXXS2SETTINGSBASE_H

#include "settingscontainer.h"

class Mtxxxs2SettingsBase
{
public:
    static SettingsContainerPtr getSettingsContainer(const QString &deviceName);
};

#endif // MTXXXS2SETTINGSBASE_H
