#ifndef MTXXXS2HOTPLUGDEVICEDETECT_H
#define MTXXXS2HOTPLUGDEVICEDETECT_H

#include "abstractfactoryi2cctrl.h"
#include "sensesettings.h"

class MTxxxs2HotplugDeviceDetect
{
public:
    static QStringList getI2cMuxerValues(AbstractFactoryI2cCtrlPtr ctrlFactory, std::shared_ptr<cSenseSettings> senseSettings);
};

#endif // MTXXXS2HOTPLUGDEVICEDETECT_H
