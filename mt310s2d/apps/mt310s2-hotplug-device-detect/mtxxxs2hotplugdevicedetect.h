#ifndef MTXXXS2HOTPLUGDEVICEDETECT_H
#define MTXXXS2HOTPLUGDEVICEDETECT_H

#include "settingscontainer.h"

class MTxxxs2HotplugDeviceDetect
{
public:
    static QStringList getI2cMuxerValues();

private:
    static SettingsContainerPtr getSettingsContainer();
    static AbstractFactoryI2cCtrlPtr getAndPrepareClampFactory();
};

#endif // MTXXXS2HOTPLUGDEVICEDETECT_H
