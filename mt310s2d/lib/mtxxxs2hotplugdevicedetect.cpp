#include "mtxxxs2hotplugdevicedetect.h"
#include "adjustmenteepromreadwrite.h"
#include "i2cmuxerpca9547.h"

// Our app has no Qt application running. So use good old printf - and dont't forget \n!

QStringList MTxxxs2HotplugDeviceDetect::getI2cMuxerValues(AbstractFactoryI2cCtrlPtr ctrlFactory,
                                                          AbstractEepromI2cFactoryPtr eepromFactory,
                                                          const I2cSettingsPtr &i2cSettings,
                                                          std::shared_ptr<cSenseSettings> senseSettings)
{
    I2cCtrlClampStatusPtr clampController = ctrlFactory->getClampStatusController();
    QStringList muxerStrings;
    QStringList channelAliasStrings;
    quint16 bitmaskAvailable;
    if (clampController->readClampStatus(bitmaskAvailable) == ZeraMControllerIo::cmddone) {
        const QList<SenseSystem::cChannelSettings*>& channelSettings = senseSettings->getChannelSettings();
        for (const SenseSystem::cChannelSettings* channelSetting : channelSettings) {
            if (channelSetting->m_nPluggedBit < 0 || channelSetting->m_nMuxChannelNo < 0)
                continue;
            if ( (bitmaskAvailable & (1<<channelSetting->m_nPluggedBit)) &&
                 !isClampOnly(channelSetting, eepromFactory, i2cSettings)) {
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

bool MTxxxs2HotplugDeviceDetect::isClampOnly(const SenseSystem::cChannelSettings *channelSetting,
                                                          const AbstractEepromI2cFactoryPtr &eepromFactory,
                                                          const I2cSettingsPtr &i2cSettings)
{
    // The clamp EEPROM is available immediately, unlike a microcontroller
    // which may take a long time to boot, so check for clamp only to reduce
    // time wasted
    printf("Check if device is clamp only...\n");
    EepromI2cDeviceInterfacePtr adjMemory = eepromFactory->createEepromOnMux(
        { i2cSettings->getDeviceNode(), i2cSettings->getI2CAdress(i2cSettings::clampFlashI2cAddress) },
        AbstractEepromI2cDevice::capacity24LC256,
        { i2cSettings->getDeviceNode(), i2cSettings->getI2CAdress(i2cSettings::muxerI2cAddress) },
        channelSetting->m_nMuxChannelNo);

    if (!adjMemory->isMemoryPlugged()) {
        printf("No clamp EEPROM found.\n");
        return false;
    }

    AdjustmentEepromReadWrite eepromReadWrite(std::move(adjMemory));
    ClampTypeBasics::ClampTypes clampType = ClampTypeBasics::readClampType(eepromReadWrite);
    if (ClampTypeBasics::isClampOnly(clampType)) {
        printf("Clamp only detected.\n");
        return true;
    }
    printf("Assume clamp + microcontroller combo.\n");
    return false;
}
