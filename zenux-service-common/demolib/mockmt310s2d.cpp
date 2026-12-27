#include "mockmt310s2d.h"
#include "mockeepromi2cfactory.h"
#include "mockfactorydevicenodepcb.h"
#include "mockserverparamgenerator.h"
#include "mockclampplugger.h"
#include "mockavailablehotplugdevices.h"
#include "controllerpersitentdata.h"
#include "simulsystemstatus.h"
#include "clampinterface.h"

MockMt310s2d::MockMt310s2d(const AbstractFactoryI2cCtrlPtr &ctrlFactory,
                           const VeinTcp::AbstractTcpNetworkFactoryPtr &tcpNetworkFactory,
                           const QString &serviceNameForAlternateDevice,
                           const QString &alternateConfigXml,
                           Mt310s2SystemInfo *alternateSystemInfo) :
    m_ctrlFactory(ctrlFactory)
{
    connect(SimulSystemStatus::getInstance(), &SimulSystemStatus::sigHotplugDevChanged,
            this, &MockMt310s2d::onSimulGuiHotplugDevChanged);

    ServerParams params = MockServerParamGenerator::createParams(serviceNameForAlternateDevice, alternateConfigXml);
    m_server = std::make_unique<cMT310S2dServer>(
        std::make_unique<SettingsContainer>(params),
        ctrlFactory,
        std::make_shared<MockFactoryDeviceNodePcb>(),
        std::make_shared<MockEepromI2cFactory>(),
        tcpNetworkFactory,
        SettingsContainer::createChannelRangeFactory(serviceNameForAlternateDevice),
        alternateSystemInfo);
    setupHotplugChannelEnable();
}

cMT310S2dServer *MockMt310s2d::getServer() const
{
    return m_server.get();
}

cSenseSettingsPtr MockMt310s2d::getSenseSettings() const
{
    return m_server->getSenseSettings();
}

void MockMt310s2d::setHotplugDevices(const AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap &deviceMap,
                                     const cSenseSettingsPtr &senseSettings, const I2cSettingsPtr &i2cSettings)
{
    quint16 interruptMask = 0;
    ControllerPersitentData::MuxChannelDeviceNameMap hotDevicesToSet;
    for (auto iter = deviceMap.constBegin(); iter!= deviceMap.constEnd(); iter++) {
        AbstractMockAllServices::hotplugI2cBus hotplugI2CBus = iter.value();
        QString channelAlias = iter.key();
        const SenseSystem::cChannelSettings* channelSetting = senseSettings->findChannelSettingByAlias1(channelAlias);
        if (channelSetting) {
            if (!hotplugI2CBus.controllerName.isEmpty()) {
                interruptMask |= (1 << channelSetting->m_nPluggedBit);
                hotDevicesToSet[channelSetting->m_nMuxChannelNo] = hotplugI2CBus;
            }
            if (ClampTypeBasics::isValidClampType(hotplugI2CBus.clamp)) {
                MockClampPlugger mockPlugger(senseSettings, i2cSettings);
                mockPlugger.initClampAdjMem(hotplugI2CBus.clamp, channelAlias);
                interruptMask |= (1 << channelSetting->m_nPluggedBit);
            }
        }
    }
    ControllerPersitentData::setHotplugDevices(hotDevicesToSet);
    ControllerPersitentData::injectInterruptFlags(interruptMask);
}

void MockMt310s2d::fireHotplugInterrupt(const AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap &deviceMap)
{
    setHotplugDevices(deviceMap, m_server->getSenseSettings(), m_server->getI2cSettings());
    m_channelAliasesHotplugI2cBus = deviceMap;
    m_server->MTIntHandler();
}

void MockMt310s2d::addStandardEmobControllers(const QStringList &channelAliases)
{
    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap deviceMap = getCurrentHotplugMap();
    for (const QString &channelAlias : channelAliases)
        deviceMap.insert(channelAlias, {"EMOB_MOCK-00V00", ClampTypeBasics::undefined});
    fireHotplugInterrupt(deviceMap);
}

void MockMt310s2d::addClamps(const QList<AbstractMockAllServices::clampParam> &clampParams)
{
    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap deviceMap = getCurrentHotplugMap();
    for (const AbstractMockAllServices::clampParam& clampParam : clampParams)
        deviceMap.insert(clampParam.channelAlias, {"", clampParam.clamp});
    fireHotplugInterrupt(deviceMap);
}

void MockMt310s2d::removeAllHotplugDevices()
{
    fireHotplugInterrupt(AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap());
}

AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap MockMt310s2d::getCurrentHotplugMap() const
{
    return m_channelAliasesHotplugI2cBus;
}

HotPluggableControllerContainerPtr MockMt310s2d::getHotPluggableControllerContainer()
{
    return m_server->getHotPluggableControllerContainer();
}

cClampInterface *MockMt310s2d::getClampInterface() const
{
    return m_server->getClampInterface();
}

GeneratorInterface *MockMt310s2d::getGeneratorInterface() const
{
    return m_server->getGeneratorInterface();
}

static const QStringList simulChannelSequence = QStringList() << "UL1" << "UL2" << "UL3" << "UAUX" << "IL1" << "IL2" << "IL3" << "IAUX";

void MockMt310s2d::onSimulGuiHotplugDevChanged(int channelIndex, int deviceIndex)
{
    const QString channelAlias = simulChannelSequence[channelIndex];
    const QStringList availableNames = MockAvailableHotplugDevices::getAvailableDeviceNames();
    QString hotplugName = availableNames[deviceIndex];
    AbstractMockAllServices::hotplugI2cBus newDevice = MockAvailableHotplugDevices::getHotDevices(hotplugName, channelAlias);
    bool change = false;
    bool addDevice = !newDevice.controllerName.isEmpty() || newDevice.clamp != ClampTypeBasics::undefined;
    if (addDevice) {
        change = !m_channelAliasesHotplugI2cBus.contains(channelAlias);
        m_channelAliasesHotplugI2cBus[channelAlias] = newDevice;
    }
    else {
        change = m_channelAliasesHotplugI2cBus.contains(channelAlias);
        m_channelAliasesHotplugI2cBus.remove(channelAlias);
    }
    if (change)
        fireHotplugInterrupt(m_channelAliasesHotplugI2cBus);
}

void MockMt310s2d::setupHotplugChannelEnable()
{
    cSenseSettingsPtr senseSettings = m_server->getSenseSettings();
    QVector<bool> enableMask(8);
    for (int i=0; i<simulChannelSequence.size(); ++i) {
        const QString &channelAlias = simulChannelSequence[i];
        const SenseSystem::cChannelSettings* channelSetting = senseSettings->findChannelSettingByAlias1(channelAlias);
        if (channelSetting != nullptr && channelSetting->m_nPluggedBit >= 0)
            enableMask[i] = true;
    }
    SimulSystemStatus::getInstance()->setChannelHotplugSupported(enableMask);
}
