#ifndef MTXXXS2HOTPLUGDEVICEDETECT_H
#define MTXXXS2HOTPLUGDEVICEDETECT_H

#include "abstracteepromi2cfactory.h"
#include "abstractfactoryi2cctrl.h"
#include "clamptypebasics.h"
#include "i2csettings.h"
#include "sensesettings.h"

class MTxxxs2HotplugDeviceDetect
{
public:
    // Clamp-only devices are skipped
    static QStringList getI2cMuxerValues(AbstractFactoryI2cCtrlPtr ctrlFactory,
                                         AbstractEepromI2cFactoryPtr eepromFactory,
                                         const I2cSettingsPtr &i2cSettings,
                                         std::shared_ptr<cSenseSettings> senseSettings);

private:
    static bool isClampOnly(const SenseSystem::cChannelSettings *channelSetting,
                                   const AbstractEepromI2cFactoryPtr &eepromFactory,
                                   const I2cSettingsPtr &i2cSettings);
};

#endif // MTXXXS2HOTPLUGDEVICEDETECT_H
