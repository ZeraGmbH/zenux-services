#include "mtxxxs2hotplugdevicedetect.h"
#include "mtxxxs2settingsbase.h"
#include "factoryi2cctrl.h"
#include "i2cmuxerpca9547.h"
#include <zenuxdeviceinfo.h>

SettingsContainerPtr MTxxxs2HotplugDeviceDetect::getSettingsContainer()
{
    const QString deviceName = ZenuxDeviceInfo::getDeviceNameFromKernelParam();
    return Mtxxxs2SettingsBase::getSettingsContainer(deviceName);
}

AbstractFactoryI2cCtrlPtr MTxxxs2HotplugDeviceDetect::getAndPrepareClampFactory()
{
    return std::make_shared<FactoryI2cCtrl>(getSettingsContainer()->getI2cSettings());
}

QStringList MTxxxs2HotplugDeviceDetect::getI2cMuxerValues()
{
    AbstractFactoryI2cCtrlPtr ctrlFactory = getAndPrepareClampFactory();
    I2cCtrlClampStatusPtr clampController = ctrlFactory->getClampStatusController();
    QStringList muxerStrings;
    QStringList channelAliasStrings;
    quint16 bitmaskAvailable;
    if (clampController->readClampStatus(bitmaskAvailable) == ZeraMControllerIo::cmddone) {
        std::shared_ptr<cSenseSettings> senseSettings = getSettingsContainer()->getSenseSettings();
        const QList<SenseSystem::cChannelSettings*>& channelSettings = senseSettings->getChannelSettings();
        for (const SenseSystem::cChannelSettings* channelSetting : channelSettings) {
            if (bitmaskAvailable & (1<<channelSetting->m_nPluggedBit)) {
                uchar muxByte = I2cMuxerPCA9547::calcControlByte(channelSetting->m_nMuxChannelNo);
                QString muxStr = QString("%1").arg(muxByte, 2, 16, QLatin1Char('0'));
                muxerStrings.append("0x" + muxStr.toUpper());
                channelAliasStrings.append(channelSetting->m_sAlias1);
            }
        }
    }
    if (channelAliasStrings.isEmpty())
        printf("No hotplugged devices detected.\n");
    else
        printf("Hotplugged devices on channels %s detected.\n", qPrintable(channelAliasStrings.join(",")));
    return muxerStrings;
}
