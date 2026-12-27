#include "mt310s2systeminterface.h"
#include "accustatusflags.h"
#include "commonscpimethods.h"
#include "zscpi_response_definitions.h"
#include <QJsonObject>
#include <QJsonDocument>
#include <QDateTime>

Mt310s2SystemInterface::Mt310s2SystemInterface(PCBServer *server,
                                               Mt310s2SystemInfo *systemInfo,
                                               const cSenseSettingsPtr &senseSettings,
                                               SenseInterfaceCommon* senseInterface,
                                               const AbstractFactoryI2cCtrlPtr &ctrlFactory,
                                               const HotPluggableControllerContainerPtr &hotPluggableControllerContainer) :
    ScpiServerConnection(server->getSCPIInterface()),
    m_pMyServer(server),
    m_systemInfo(systemInfo),
    m_senseSettings(senseSettings),
    m_senseInterface(senseInterface),
    m_ctrlFactory(ctrlFactory),
    m_hotPluggableControllerContainer(hotPluggableControllerContainer),
    m_delayedChangeTriggerForMissingAccuVersionTimer(TimerFactoryQt::createSingleShot(10000))
{
    if (m_hotPluggableControllerContainer)
        connect(m_hotPluggableControllerContainer.get(), &HotPluggableControllerContainer::sigControllersChanged, this, [=]() {
            qInfo("Hot plug controllers changed.");
            triggerVersionInfoChanges();
        });

    // Hack: On startup we miss Accu controller version - force client to read again
    connect(m_delayedChangeTriggerForMissingAccuVersionTimer.get(), &TimerTemplateQt::sigExpired, this, [&]() {
        triggerVersionInfoChanges();
    });
}


void Mt310s2SystemInterface::initSCPIConnection()
{
    addDelegate("SYSTEM:VERSION", "SERVER", SCPI::isQuery, m_scpiInterface, SystemSystem::cmdVersionServer);
    addDelegate("SYSTEM:VERSION", "DEVICE", SCPI::isQuery, m_scpiInterface, SystemSystem::cmdVersionDevice);
    addDelegate("SYSTEM:VERSION", "PCB", SCPI::isQuery, m_scpiInterface, SystemSystem::cmdVersionPCB, &m_allPCBVersion);
    addDelegate("SYSTEM:VERSION", "CTRL", SCPI::isQuery, m_scpiInterface, SystemSystem::cmdVersionCTRL, &m_allCtrlVersion);
    addDelegate("SYSTEM:EMOB", "CHANNEL", SCPI::isQuery, m_scpiInterface, SystemSystem::cmdGetChannels);
    addDelegate("SYSTEM:VERSION", "FPGA", SCPI::isQuery, m_scpiInterface, SystemSystem::cmdVersionFPGA);
    addDelegate("SYSTEM", "SERIAL", SCPI::isQuery | SCPI::isCmdwP , m_scpiInterface, SystemSystem::cmdSerialNumber);
    addDelegate("SYSTEM:ADJUSTMENT:FLASH", "WRITE", SCPI::isCmd, m_scpiInterface, SystemSystem::cmdAdjFlashWrite);
    addDelegate("SYSTEM:ADJUSTMENT:FLASH", "READ", SCPI::isCmd, m_scpiInterface, SystemSystem::cmdAdjFlashRead);
    addDelegate("SYSTEM:ADJUSTMENT", "XML", SCPI::isQuery | SCPI::isCmdwP, m_scpiInterface, SystemSystem::cmdAdjXMLImportExport);
    // Obsolete???
        addDelegate("SYSTEM:ADJUSTMENT:XML", "WRITE", SCPI::isCmdwP, m_scpiInterface, SystemSystem::cmdAdjXMLWrite);
        addDelegate("SYSTEM:ADJUSTMENT:XML", "READ", SCPI::isCmdwP, m_scpiInterface, SystemSystem::cmdAdjXMLRead);
    // End Obsolete???
    addDelegate("SYSTEM:ADJUSTMENT:FLASH", "CHKSUM", SCPI::isQuery, m_scpiInterface, SystemSystem::cmdAdjFlashChksum);
    addDelegate("SYSTEM:INTERFACE", "READ", SCPI::isQuery, m_scpiInterface, SystemSystem::cmdInterfaceRead);
}

void Mt310s2SystemInterface::onAccuStatusChanged(uint8_t status)
{
    bool accuPlugged = status & (1<<bp_Battery_Present);
    if (m_currAccuPlugged != accuPlugged) {
        m_currAccuPlugged = accuPlugged;
        QString pluggedString = m_currAccuPlugged ? "plugged" : "unplugged";
        qInfo("Accu was detected as %s.", qPrintable(pluggedString));
        triggerVersionInfoChanges();
        if (!m_initialDelayTriggerDone) {
            m_initialDelayTriggerDone = true;
            m_delayedChangeTriggerForMissingAccuVersionTimer->start();
        }
    }
}

void Mt310s2SystemInterface::executeProtoScpi(int cmdCode, const ProtonetCommandPtr &protoCmd)
{
    switch (cmdCode)
    {
    case SystemSystem::cmdVersionServer:
        protoCmd->m_sOutput = scpiReadServerVersion(protoCmd->m_sInput);
        break;
    case SystemSystem::cmdVersionDevice:
        protoCmd->m_sOutput = scpiReadDeviceVersion(protoCmd->m_sInput);
        break;
    case SystemSystem::cmdVersionPCB:
        protoCmd->m_sOutput = scpiReadPCBVersion(protoCmd->m_sInput);
        break;
    case SystemSystem::cmdVersionCTRL:
        protoCmd->m_sOutput = scpiReadAllCTRLVersions(protoCmd->m_sInput);
        break;
    case SystemSystem::cmdVersionFPGA:
        protoCmd->m_sOutput = scpiReadFPGAVersion(protoCmd->m_sInput);
        break;
    case SystemSystem::cmdSerialNumber:
        protoCmd->m_sOutput = scpiReadWriteSerialNumber(protoCmd->m_sInput);
        break;
    case SystemSystem::cmdAdjFlashWrite:
        protoCmd->m_sOutput = scpiAdjFlashWrite(protoCmd->m_sInput);
        break;
    case SystemSystem::cmdAdjFlashRead:
        protoCmd->m_sOutput = scpiAdjFlashRead(protoCmd->m_sInput);
        break;
    case SystemSystem::cmdAdjXMLImportExport:
        protoCmd->m_sOutput = scpiAdjXmlImportExport(protoCmd->m_sInput);
        break;
    case SystemSystem::cmdAdjXMLWrite:
        protoCmd->m_sOutput = scpiAdjXMLWrite(protoCmd->m_sInput);
        break;
    case SystemSystem::cmdAdjXMLRead:
        protoCmd->m_sOutput = scpiAdjXMLRead(protoCmd->m_sInput);
        break;
    case SystemSystem::cmdAdjFlashChksum:
        protoCmd->m_sOutput = scpiAdjFlashChksum(protoCmd->m_sInput);
        break;
    case SystemSystem::cmdInterfaceRead:
        protoCmd->m_sOutput = CommonScpiMethods::handleScpiInterfaceRead(m_scpiInterface, protoCmd->m_sInput);
        break;
    case SystemSystem::cmdGetChannels:
        protoCmd->m_sOutput = readChannelsConnected();
        break;
    }

    if (protoCmd->m_bwithOutput)
        emit cmdExecutionDone(protoCmd);
}

QString Mt310s2SystemInterface::scpiReadServerVersion(const QString &scpi)
{
    cSCPICommand cmd = scpi;
    if ( cmd.isQuery() )
        return m_pMyServer->getVersion();
    else
        return ZSCPI::scpiAnswer[ZSCPI::nak];
}


QString Mt310s2SystemInterface::scpiReadDeviceVersion(const QString &scpi)
{
    cSCPICommand cmd = scpi;
    if (cmd.isQuery()) {
        if (m_systemInfo->dataRead())
            return m_systemInfo->getDeviceVersion();
        else
            return ZSCPI::scpiAnswer[ZSCPI::errexec];
    }
    else
        return ZSCPI::scpiAnswer[ZSCPI::nak];
}


QString Mt310s2SystemInterface::scpiReadDeviceName(const QString &scpi)
{
    cSCPICommand cmd = scpi;
    if (cmd.isQuery()) {
        if (m_systemInfo->dataRead())
            return m_systemInfo->getDeviceName();
        else
            return ZSCPI::scpiAnswer[ZSCPI::errexec];
    }
    else
        return ZSCPI::scpiAnswer[ZSCPI::nak];
}


QString Mt310s2SystemInterface::scpiReadPCBVersion(const QString &scpi)
{
    cSCPICommand cmd = scpi;
    if (cmd.isQuery()) {
        if (m_systemInfo->dataRead()) {
            updateAllPCBsVersion();
            return m_allPCBVersion.getString();
        }
        else
            return ZSCPI::scpiAnswer[ZSCPI::errexec];
    }
    else
        return ZSCPI::scpiAnswer[ZSCPI::nak];
}


QString Mt310s2SystemInterface::scpiReadAllCTRLVersions(const QString &scpi)
{
    cSCPICommand cmd = scpi;
    if (cmd.isQuery()) {
        if (m_systemInfo->dataRead()) {
            updateAllCtrlVersionsJson();
            return m_allCtrlVersion.getString();
        }
        else
            return ZSCPI::scpiAnswer[ZSCPI::errexec];
    }
    else
        return ZSCPI::scpiAnswer[ZSCPI::nak];
}

void Mt310s2SystemInterface::triggerVersionInfoChanges()
{
    qInfo("Retrigger version info changes");
    m_allCtrlVersion.forceTrigger();
    m_allPCBVersion.forceTrigger();
}

QString Mt310s2SystemInterface::scpiReadFPGAVersion(const QString &scpi)
{
    cSCPICommand cmd = scpi;
    if (cmd.isQuery()) {
        if (m_systemInfo->dataRead())
            return m_systemInfo->getLCAVersion();
        else
            return ZSCPI::scpiAnswer[ZSCPI::errexec];
    }
    else
        return ZSCPI::scpiAnswer[ZSCPI::nak];
}


QString Mt310s2SystemInterface::scpiReadWriteSerialNumber(const QString &scpi)
{
    ZeraMControllerIo::atmelRM ret = ZeraMControllerIo::cmdfault;
    QString s;
    cSCPICommand cmd = scpi;

    if (cmd.isQuery())
    {
        {
            if (m_systemInfo->dataRead())
                s = m_systemInfo->getSerialNumber();
            else
                s = ZSCPI::scpiAnswer[ZSCPI::errexec];
        }
    }
    else
    {
        if (cmd.isCommand(1))
        {
            QString Serial = cmd.getParam(0);
            ret = m_ctrlFactory->getDeviceIdentController()->writeSerialNumber(Serial);
            m_systemInfo->getSystemInfo(); // read back info
        }

        genAnswer(ret, s);
    }

    return s;
}


QString Mt310s2SystemInterface::scpiAdjFlashWrite(const QString &scpi)
{
    cSCPICommand cmd = scpi;
    if (cmd.isCommand(1) && (cmd.getParam(0) == ""))
    {
        bool enable;
        if (m_ctrlFactory->getPermissionCheckController()->hasPermission(enable))
        {
            if (enable)
            {
                if (m_senseInterface->exportAdjData(QDateTime::currentDateTime()))
                    return ZSCPI::scpiAnswer[ZSCPI::ack];
                else
                    return ZSCPI::scpiAnswer[ZSCPI::errexec];
            }
            else
                return ZSCPI::scpiAnswer[ZSCPI::erraut];
        }
        else
            return ZSCPI::scpiAnswer[ZSCPI::errexec];
    }

    return ZSCPI::scpiAnswer[ZSCPI::nak];
}


QString Mt310s2SystemInterface::scpiAdjFlashRead(const QString &scpi)
{
    cSCPICommand cmd = scpi;

    if (cmd.isCommand(1) && (cmd.getParam(0) == ""))
    {
        if (m_senseInterface->importAdjData())
            return ZSCPI::scpiAnswer[ZSCPI::ack];
        else
            return ZSCPI::scpiAnswer[ZSCPI::errexec];
    }

    return ZSCPI::scpiAnswer[ZSCPI::nak];
}


QString Mt310s2SystemInterface::scpiAdjXmlImportExport(const QString &scpi)
{
    QString s;
    cSCPICommand cmd = scpi;
    if (cmd.isQuery()) {
        s = m_senseInterface->exportXMLString(-1);
        s.replace("\n", "");
    }
    else {
        bool enable;
        if (m_ctrlFactory->getPermissionCheckController()->hasPermission(enable)) {
            if (enable) {
                QString XML = cmd.getParam();
                if (!m_senseInterface->importAdjXMLString(XML))
                    s = ZSCPI::scpiAnswer[ZSCPI::errxml];
                else
                {
                    m_senseInterface->computeSenseAdjData();
                    if (!m_senseInterface->exportAdjData(QDateTime::currentDateTime()))
                        s = ZSCPI::scpiAnswer[ZSCPI::errexec];
                    else
                        s = ZSCPI::scpiAnswer[ZSCPI::ack];
                }
            }
            else
                s = ZSCPI::scpiAnswer[ZSCPI::erraut];
        }
        else
            s = ZSCPI::scpiAnswer[ZSCPI::errexec];
    }
    return s;
}


QString Mt310s2SystemInterface::scpiAdjXMLWrite(const QString &scpi)
{
    cSCPICommand cmd = scpi;

    if (cmd.isCommand(1))
    {
        QString filename = cmd.getParam(0);
        if (m_senseInterface->exportAdTojXMLFile(filename))
            return ZSCPI::scpiAnswer[ZSCPI::ack];
        else
            return ZSCPI::scpiAnswer[ZSCPI::errexec];
    }
    else
        return ZSCPI::scpiAnswer[ZSCPI::nak];
}


QString Mt310s2SystemInterface::scpiAdjXMLRead(const QString &scpi)
{
    cSCPICommand cmd = scpi;

    if (cmd.isCommand(1))
    {
        bool enable;
        if (m_ctrlFactory->getPermissionCheckController()->hasPermission(enable))
        {
            if (enable)
            {
                QString filename = cmd.getParam(0);
                if (m_senseInterface->importAdjXMLFile(filename))
                    return ZSCPI::scpiAnswer[ZSCPI::ack];
                else
                    return ZSCPI::scpiAnswer[ZSCPI::errexec];
            }
            else
                return ZSCPI::scpiAnswer[ZSCPI::erraut];
        }
        else
            return ZSCPI::scpiAnswer[ZSCPI::errexec];
    }

    return ZSCPI::scpiAnswer[ZSCPI::nak];
}


QString Mt310s2SystemInterface::scpiAdjFlashChksum(const QString &scpi)
{
    cSCPICommand cmd = scpi;
    if (cmd.isQuery())
        return QString("0x%1").arg(m_senseInterface->getAdjChecksum()); // hex output
    else
        return ZSCPI::scpiAnswer[ZSCPI::nak];
}

void Mt310s2SystemInterface::updateAllCtrlVersionsJson()
{
    qInfo("Update all controller versions...");
    QJsonObject object;
    object.insert("Relay controller version", m_systemInfo->getCTRLVersion());
    object.insert("System controller version", m_systemInfo->getSysCTRLVersion());
    HotControllerMap hotpluggableControllers = m_hotPluggableControllerContainer->getCurrentControllers();
    QJsonObject emobCtrlVersions;
    for (auto it = hotpluggableControllers.cbegin(); it != hotpluggableControllers.cend(); ++it) {
        const HotControllers &controller = it.value();
        QString version;
        controller.m_commonController->readCTRLVersion(version);

        emobCtrlVersions.insert("Emob controller version", version);
        QString channelMName = it.key();
        SenseSystem::cChannelSettings *channelSetting = m_senseSettings->findChannelSettingByMxName(channelMName);
        if (channelSetting)
            object.insert(channelSetting->m_sAlias1, emobCtrlVersions);
    }
    if (m_currAccuPlugged) {
        I2cCtrlCommonInfoPtrUnique controller = m_ctrlFactory->getCommonInfoController(AbstractFactoryI2cCtrl::CTRL_TYPE_ACCU);
        QString version;
        controller->readCTRLVersion(version);
        object.insert("Accu controller version", version);
    }
    QJsonDocument doc(object);
    m_allCtrlVersion = doc.toJson(QJsonDocument::Compact);
    qInfo("Controller versions were updated.");
}

void Mt310s2SystemInterface::updateAllPCBsVersion()
{
    qInfo("Update all pcb info...");
    QJsonObject object;
    object.insert("Relay PCB version", m_systemInfo->getPCBVersion());
    object.insert("System PCB version", m_systemInfo->getSysPCBVersion());
    HotControllerMap hotpluggableControllers = m_hotPluggableControllerContainer->getCurrentControllers();
    for (auto it = hotpluggableControllers.cbegin(); it != hotpluggableControllers.cend(); ++it) {
        const HotControllers &controller = it.value();
        QString version;
        controller.m_commonController->readPCBInfo(version);
        QString instrumentSubType;
        controller.m_emobController->readEmobInstrumentSubType(instrumentSubType);

        QJsonObject emobCtrlVersions;
        emobCtrlVersions.insert("Emob PCB version", version);
        emobCtrlVersions.insert("Emob subtype", instrumentSubType);

        QString channelMName = it.key();
        SenseSystem::cChannelSettings *channelSetting = m_senseSettings->findChannelSettingByMxName(channelMName);
        if (channelSetting)
            object.insert(channelSetting->m_sAlias1, emobCtrlVersions);
    }
    if (m_currAccuPlugged) {
        I2cCtrlCommonInfoPtrUnique controller = m_ctrlFactory->getCommonInfoController(AbstractFactoryI2cCtrl::CTRL_TYPE_ACCU);
        QString version;
        controller->readPCBInfo(version);
        object.insert("Accu PCB version", version);
    }
    QJsonDocument doc(object);
    m_allPCBVersion = doc.toJson(QJsonDocument::Compact);
    qInfo("Pcb info were updated.");
}

QString Mt310s2SystemInterface::readChannelsConnected()
{
    QStringList channelAliasList;
    for (auto channel: m_senseSettings->getChannelSettings()) {
        if (channel->m_nPluggedBit != -1)
            channelAliasList.append(channel->m_sAlias1);
    }
    return channelAliasList.join(",");
}

void Mt310s2SystemInterface::genAnswer(int select, QString &answer)
{
    switch (select)
    {
    case ZeraMControllerIo::cmddone:
        answer = ZSCPI::scpiAnswer[ZSCPI::ack];
        break;
    case ZeraMControllerIo::cmdfault:
        answer = ZSCPI::scpiAnswer[ZSCPI::nak];
        break;
    case ZeraMControllerIo::cmdexecfault:
        answer = ZSCPI::scpiAnswer[ZSCPI::errexec];
        break;
    }
}
