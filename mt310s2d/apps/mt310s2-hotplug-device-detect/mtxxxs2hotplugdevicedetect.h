#ifndef MTXXXS2HOTPLUGDEVICEDETECT_H
#define MTXXXS2HOTPLUGDEVICEDETECT_H

#include "settingscontainer.h"

class MTxxxs2HotplugDeviceDetect
{
public:
    static SettingsContainerPtr getSettingsContainer(const QString &serviceName, bool testMode);
    static std::unique_ptr<cSenseSettings> getSenseSettings(const QString &xmlFileName);
    static AbstractFactoryI2cCtrlPtr getAndPrepareClampFactory(const QString &serviceName, bool testMode);
    static QStringList getI2cMuxerValues(const QString &serviceName, bool testMode);
    static bool isDeviceSupported(const QString &deviceName);
};

#endif // MTXXXS2HOTPLUGDEVICEDETECT_H
