#include "mockclampplugger.h"
#include "mockeepromdevice.h"
#include "clamptypebasics.h"
#include <QFile>

MockClampPlugger::MockClampPlugger(const cSenseSettingsPtr &senseSettings, const I2cSettingsPtr &i2cSettings) :
    m_senseSettings(senseSettings),
    m_i2cSettings(i2cSettings)
{
}

QByteArray MockClampPlugger::getFreshEEpromData(int clampType)
{
    Q_INIT_RESOURCE(clamps);
    if (ClampTypeBasics::isValidClampType(clampType)) {
        const QString clampName = ClampTypeBasics::getClampTypeName(clampType);
        const QString fileName = ":/clamps/fresh/" + clampName + ".eeprom";
        QFile eepromFile(fileName);
        if (eepromFile.open(QFile::ReadOnly))
            return eepromFile.readAll();
        else
            qCritical("Mock EEPROM file %s not found! All clamp EEPROMS are generated in /tmp/clamps/fresh", qPrintable(fileName));
    }
    return QByteArray();
}

void MockClampPlugger::initClampAdjMem(int clampType, const QString &channelAlias)
{
    const QByteArray clampData = getFreshEEpromData(clampType);
    QByteArray eepromData(AbstractEepromI2cDevice::capacity24LC256, 0xFF);
    for (int byte=0; byte<clampData.size(); ++byte)
        eepromData[byte] = clampData[byte];

    SenseSystem::cChannelSettings *channelSettingClamp = m_senseSettings->findChannelSettingByAlias1(channelAlias);
    Q_ASSERT(channelSettingClamp);
    MockEepromDevice::setData({m_i2cSettings->getDeviceNode(), m_i2cSettings->getI2CAdress(i2cSettings::clampFlashI2cAddress)},
                              eepromData,
                              {m_i2cSettings->getDeviceNode(), m_i2cSettings->getI2CAdress(i2cSettings::muxerI2cAddress)},
                              channelSettingClamp->m_nMuxChannelNo);
}
