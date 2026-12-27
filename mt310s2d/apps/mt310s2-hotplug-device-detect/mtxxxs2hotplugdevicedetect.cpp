#include "mtxxxs2hotplugdevicedetect.h"
#include "demofactoryi2cctrl.h"
#include "mt310s2dglobal.h"
#include "mockserverparamgenerator.h"
#include "controllerpersitentdata.h"
#include "factoryi2cctrl.h"
#include "i2cmuxerpca9547.h"

SettingsContainerPtr MTxxxs2HotplugDeviceDetect::getSettingsContainer(const QString &serviceName, bool testMode)
{
    SettingsContainer::TServiceConfig config = SettingsContainer::getServiceConfig(serviceName);
    const QString dirName = "/etc/zera/" + serviceName + "/";
    ServerParams defaultParams {
        8,
        ServerName,
        ServerVersion,
        dirName + config.xsdFileName,
        dirName + config.xmlFileName
    };
    if (testMode)
        defaultParams = MockServerParamGenerator::createParams(serviceName);
    return std::make_unique<SettingsContainer>(defaultParams);
}

std::unique_ptr<cSenseSettings> MTxxxs2HotplugDeviceDetect::getSenseSettings(const QString &xmlFileName)
{
    Zera::XMLConfig::cReader m_xmlConfigReader;
    std::unique_ptr<cSenseSettings> senseSettings = std::make_unique<cSenseSettings>(&m_xmlConfigReader, 8);
    QObject::connect(&m_xmlConfigReader, &Zera::XMLConfig::cReader::valueChanged, senseSettings.get(), &cSenseSettings::configXMLInfo);
    m_xmlConfigReader.loadXMLFile(xmlFileName);
    return senseSettings;
}

AbstractFactoryI2cCtrlPtr MTxxxs2HotplugDeviceDetect::getAndPrepareClampFactory(const QString &serviceName, bool testMode)
{
    std::unique_ptr<cSenseSettings> senseSettings = getSenseSettings(getSettingsContainer(serviceName, testMode)->getServerParams().getXmlFile());
    const QList<SenseSystem::cChannelSettings*>& channelSettings = senseSettings->getChannelSettings();
    if (testMode) {
        AbstractFactoryI2cCtrlPtr ctrlFactory = std::make_shared<DemoFactoryI2cCtrl>(getSettingsContainer(serviceName, testMode));
        for (const SenseSystem::cChannelSettings* channelSetting : channelSettings) {
            if (channelSetting->m_nPluggedBit >= 0 && channelSetting->m_nMuxChannelNo >= 0)
                ControllerPersitentData::getData().m_clampConnectMask |= (1<<channelSetting->m_nPluggedBit);
        }
        return ctrlFactory;
    }
    return std::make_shared<FactoryI2cCtrl>(getSettingsContainer(serviceName, testMode)->getI2cSettings());
}

QStringList MTxxxs2HotplugDeviceDetect::getI2cMuxerValues(const QString &serviceName, bool testMode)
{
    AbstractFactoryI2cCtrlPtr ctrlFactory = getAndPrepareClampFactory(serviceName, testMode);
    I2cCtrlClampStatusPtr clampController = ctrlFactory->getClampStatusController();
    QStringList muxerStrings;
    QStringList channelAliasStrings;
    quint16 bitmaskAvailable;
    if (clampController->readClampStatus(bitmaskAvailable) == ZeraMControllerIo::cmddone) {
        std::unique_ptr<cSenseSettings> senseSettings = getSenseSettings(getSettingsContainer(serviceName, testMode)->getServerParams().getXmlFile());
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

bool MTxxxs2HotplugDeviceDetect::isDeviceSupported(const QString &deviceName)
{
    const QStringList supportedDevices = QStringList() << "mt310s2" << "mt581s2";
    if (!supportedDevices.contains(deviceName)) {
        fprintf(stderr, "Invalid device name '%s' - supported are: %s!\n",
                qPrintable(deviceName), qPrintable(supportedDevices.join(" / ")));
        return false;
    }
    return true;
}
