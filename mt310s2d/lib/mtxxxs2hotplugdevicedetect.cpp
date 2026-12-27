#include "mtxxxs2hotplugdevicedetect.h"
#include "i2cmuxerpca9547.h"

QStringList MTxxxs2HotplugDeviceDetect::getI2cMuxerValues(AbstractFactoryI2cCtrlPtr ctrlFactory, std::shared_ptr<cSenseSettings> senseSettings)
{
    I2cCtrlClampStatusPtr clampController = ctrlFactory->getClampStatusController();
    QStringList muxerStrings;
    QStringList channelAliasStrings;
    quint16 bitmaskAvailable;
    if (clampController->readClampStatus(bitmaskAvailable) == ZeraMControllerIo::cmddone) {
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
