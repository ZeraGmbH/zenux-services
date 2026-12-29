#include "eeprom24lcxxxpca9547factory.h"
#include "mtxxxs2hotplugdevicedetect.h"
#include "factoryi2cctrl.h"
#include "mtxxxs2settingsbase.h"
#include <zenuxdeviceinfo.h>
#include <QFile>

// A shell script helper for multiple firmware update
// It creates the file /tmp/hotplug-i2c-mux-info containing space separated
// PCA9547 muxer values for devices detected e.g for IL1,IL2,IL3,IAUX
// 0x09 0x0A 0x0B 0x0C

int main( int argc, char *argv[] )
{
    const QString deviceName = ZenuxDeviceInfo::getDeviceNameFromKernelParam();
    SettingsContainerPtr settingsContainer = Mtxxxs2SettingsBase::getSettingsContainer(deviceName);
    std::shared_ptr<cSenseSettings> senseSettings = settingsContainer->getSenseSettings();
    AbstractFactoryI2cCtrlPtr i2cCtlFactory = std::make_shared<FactoryI2cCtrl>(settingsContainer->getI2cSettings());

    QStringList muxerStrings = MTxxxs2HotplugDeviceDetect::getI2cMuxerValues(i2cCtlFactory,
                                                                             std::make_shared<Eeprom24LCxxxPca9547Factory>(),
                                                                             settingsContainer->getI2cSettings(),
                                                                             senseSettings);

    QFile file("/tmp/hotplug-i2c-mux-info");
    if (file.open(QFile::WriteOnly)) {
        file.write(muxerStrings.join(" ").toLocal8Bit());
        file.close();
    }
    return 0;
}
