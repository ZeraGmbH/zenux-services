#include "mt310s2senseinterface.h"
#include "mt310s2dglobal.h"
#include "zscpi_response_definitions.h"

Mt310s2SenseInterface::Mt310s2SenseInterface(const std::shared_ptr<cSCPI> &scpiInterface,
                                             const cSenseSettingsPtr &senseSettings,
                                             EepromI2cDeviceInterfacePtr adjMemory,
                                             SystemInfo *systemInfo,
                                             const AbstractChannelRangeFactoryPtr &rangeFactory,
                                             const AbstractFactoryI2cCtrlPtr &ctrlFactory) :
    SenseInterfaceCommon(scpiInterface,
                         systemInfo,
                         senseSettings,
                         std::move(adjMemory),
                         rangeFactory,
                         ctrlFactory,
                         QHash<QString, int>{{"AC", modeAC}, {"HF", modeHF}, {"ADJ", modeADJ}})
{
    injectAdjToChannelRanges();
    setSenseMode("AC");
    setNotifierSenseChannelCat(); // only prepared for !!! since we don't have hot plug for measuring channels yet
}

QString Mt310s2SenseInterface::getPcbName()
{
    return LeiterkartenName;
}

QString Mt310s2SenseInterface::getXmlType()
{
    return "PCBAdjustmentData";
}

bool Mt310s2SenseInterface::isRangePartOfAdjXmlExport(SenseRangeCommon *range)
{
    return range->getMMask() & Direct;
}

const char *Mt310s2SenseInterface::getAdjExportedVersion()
{
    return ServerVersion;
}

QString Mt310s2SenseInterface::scpiReadSenseGroupCatalog(const QString &scpi)
{
    cSCPICommand cmd = scpi;
    if (cmd.isQuery())
        return ";"; // this server has no grouping constraints
    return ZSCPI::scpiAnswer[ZSCPI::nak];
}

bool Mt310s2SenseInterface::setSenseMode(const QString &modeStr)
{
    if (m_availSenseModesHash.contains(modeStr)) {
        quint8 mode = m_availSenseModesHash[modeStr];
        for (auto channel : qAsConst(m_channelList))
            channel->setMMode(mode);
        m_currSenseMode = modeStr;
        setNotifierSenseMMode();
        return true;
    }
    return false;
}
