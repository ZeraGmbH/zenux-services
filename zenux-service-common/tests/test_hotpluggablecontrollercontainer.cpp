#include "test_hotpluggablecontrollercontainer.h"
#include "controllerpersitentdata.h"
#include "testhotplugi2cctrlcommoninfo.h"
#include "testhotplugctrlfactoryi2cctrl.h"
#include "hotpluggablecontrollercontainer.h"
#include "settingscontainer.h"
#include <mocktcpnetworkfactory.h>
#include <timerfactoryqtfortest.h>
#include <timemachinefortest.h>
#include <QSignalSpy>
#include <QTest>

QTEST_MAIN(test_hotpluggablecontrollercontainer);

void test_hotpluggablecontrollercontainer::initTestCase()
{
    qputenv("QT_FATAL_CRITICALS", "1");
    TimerFactoryQtForTest::enableTest();
    m_tcpNetworkFactory = VeinTcp::MockTcpNetworkFactory::create();
    m_resman = std::make_unique<ResmanRunFacade>(m_tcpNetworkFactory);
}

void test_hotpluggablecontrollercontainer::initTestCase_data()
{
    QTest::addColumn<QString>("serviceNameForAlternateDevice");
    QTest::newRow("MT310s2") << QString("mt310s2d");
    QTest::newRow("MT581s2") << QString("mt581s2d");
}

void test_hotpluggablecontrollercontainer::init()
{
    QFETCH_GLOBAL(QString, serviceNameForAlternateDevice);
    m_i2cSettings = std::make_shared<TestI2cSettings>(&m_configReader);
    m_senseSettings = std::make_shared<cSenseSettings>(&m_configReader, 8 /*mt310s2*/);

    m_ctrlFactory = std::make_shared<TestHotPlugCtrlFactoryI2cCtrl>(m_i2cSettings, m_senseSettings);
    connect(&m_configReader, &Zera::XMLConfig::cReader::valueChanged,
            m_i2cSettings.get(), &I2cSettings::configXMLInfo);
    connect(&m_configReader, &Zera::XMLConfig::cReader::valueChanged,
            m_senseSettings.get(), &cSenseSettings::configXMLInfo);
    SettingsContainer::TServiceConfig config = SettingsContainer::getServiceConfig(serviceNameForAlternateDevice);
    m_configReader.loadXMLFile(QStringLiteral(CONFIG_SOURCES_MT310S2D) + "/" + config.xmlFileName);
}

void test_hotpluggablecontrollercontainer::cleanup()
{
    m_mt310s2d = nullptr;
    TimeMachineObject::feedEventLoop();
    ControllerPersitentData::cleanupPersitentData();
}

void test_hotpluggablecontrollercontainer::initNoController()
{
    m_i2cSettings->setI2cAddressesEmob(QString(), 0, 0);
    HotPluggableControllerContainer container(m_i2cSettings, m_ctrlFactory);
    HotControllerMap controllers = container.getCurrentControllers();
    QCOMPARE(controllers.size(), 0);
}

void test_hotpluggablecontrollercontainer::mt310s2AllVoltageNotPluggable()
{
    m_i2cSettings->setI2cAddressesEmob(QString(), 0, 0);
    HotPluggableControllerContainer container(m_i2cSettings, m_ctrlFactory);
    container.startActualizeEmobControllers(getChannelPlugMask("UL1"), m_senseSettings, 1000);
    container.startActualizeEmobControllers(getChannelPlugMask("UL2"), m_senseSettings, 1000);
    container.startActualizeEmobControllers(getChannelPlugMask("UL3"), m_senseSettings, 1000);
    container.startActualizeEmobControllers(getChannelPlugMask("UAUX"), m_senseSettings, 1000);
    HotControllerMap controllers = container.getCurrentControllers();
    QCOMPARE(controllers.size(), 0);
}

void test_hotpluggablecontrollercontainer::addI1Controller()
{
    createServers();
    HotPluggableControllerContainerPtr container = m_mt310s2d->getHotPluggableControllerContainer();
    QSignalSpy spy(container.get(), &HotPluggableControllerContainer::sigControllersChanged);

    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap deviceMap;
    deviceMap.insert("IL1", {"EMOB", cClamp::undefined});
    m_mt310s2d->fireHotplugInterrupt(deviceMap);
    TimeMachineObject::feedEventLoop();

    HotControllerMap controllers = container->getCurrentControllers();
    QCOMPARE(controllers.size(), 1);
    QVERIFY(controllers.contains(getChannelMName("IL1")));
}

void test_hotpluggablecontrollercontainer::addI1I2Controllers()
{
    createServers();
    HotPluggableControllerContainerPtr container = m_mt310s2d->getHotPluggableControllerContainer();
    QSignalSpy spy(container.get(), &HotPluggableControllerContainer::sigControllersChanged);

    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap deviceMap;
    deviceMap.insert("IL1", {"EMOB", cClamp::undefined});
    deviceMap.insert("IL2", {"EMOB", cClamp::undefined});
    m_mt310s2d->fireHotplugInterrupt(deviceMap);
    TimeMachineObject::feedEventLoop();

    HotControllerMap controllers = container->getCurrentControllers();
    QCOMPARE(controllers.size(), 2);
    QVERIFY(controllers.contains(getChannelMName("IL1")));
    QVERIFY(controllers.contains(getChannelMName("IL2")));
}

void test_hotpluggablecontrollercontainer::addI1ControllerTwice()
{
    createServers();
    HotPluggableControllerContainerPtr container = m_mt310s2d->getHotPluggableControllerContainer();
    QSignalSpy spy(container.get(), &HotPluggableControllerContainer::sigControllersChanged);

    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap deviceMap;
    deviceMap.insert("IL1", {"EMOB", cClamp::undefined});
    m_mt310s2d->fireHotplugInterrupt(deviceMap);
    TimeMachineObject::feedEventLoop();
    m_mt310s2d->fireHotplugInterrupt(deviceMap);
    TimeMachineObject::feedEventLoop();

    HotControllerMap controllers = container->getCurrentControllers();
    QCOMPARE(controllers.size(), 1);
    QVERIFY(controllers.contains(getChannelMName("IL1")));
}

void test_hotpluggablecontrollercontainer::addI1I2ControllerRemoveI2()
{
    createServers();
    HotPluggableControllerContainerPtr container = m_mt310s2d->getHotPluggableControllerContainer();
    QSignalSpy spy(container.get(), &HotPluggableControllerContainer::sigControllersChanged);

    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap deviceMap;
    deviceMap.insert("IL1", {"EMOB", cClamp::undefined});
    deviceMap.insert("IL2", {"EMOB", cClamp::undefined});
    m_mt310s2d->fireHotplugInterrupt(deviceMap);
    TimeMachineObject::feedEventLoop();
    deviceMap.remove("IL2");
    m_mt310s2d->fireHotplugInterrupt(deviceMap);
    TimeMachineObject::feedEventLoop();

    HotControllerMap controllers = container->getCurrentControllers();
    QCOMPARE(controllers.size(), 1);
    QVERIFY(controllers.contains(getChannelMName("IL1")));
}

void test_hotpluggablecontrollercontainer::addI1ControllerCheckI2cSettings()
{
    m_i2cSettings->setI2cAddressesEmob("foo", 1, 2);
    createServers();

    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap deviceMap;
    deviceMap.insert("IL1", {"EMOB", cClamp::undefined});
    m_mt310s2d->fireHotplugInterrupt(deviceMap);
    TimeMachineObject::feedEventLoop();

    HotPluggableControllerContainerPtr container = m_mt310s2d->getHotPluggableControllerContainer();
    HotControllerMap controllers = container->getCurrentControllers();
    QCOMPARE(controllers.size(), 1);
    QVERIFY(controllers.contains(getChannelMName("IL1")));
    HotControllers controller = controllers[getChannelMName("IL1")];

    TestHotplugI2cCtrlCommonInfo *testController = static_cast<TestHotplugI2cCtrlCommonInfo*>(controller.m_commonController.get());
    QCOMPARE(testController->getDevnode(), "foo");
    QCOMPARE(testController->getAdrCtrl(), 1);
    QCOMPARE(testController->getAdrMux(), 2);
}

void test_hotpluggablecontrollercontainer::addI1I2I3IAuxControllerCheckMuxSettings()
{
    createServers();

    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap deviceMap;
    deviceMap.insert("IL1", {"EMOB", cClamp::undefined});
    deviceMap.insert("IL2", {"EMOB", cClamp::undefined});
    deviceMap.insert("IL3", {"EMOB", cClamp::undefined});
    deviceMap.insert("IAUX", {"EMOB", cClamp::undefined});
    m_mt310s2d->fireHotplugInterrupt(deviceMap);
    TimeMachineObject::feedEventLoop();

    HotPluggableControllerContainerPtr container = m_mt310s2d->getHotPluggableControllerContainer();
    HotControllerMap controllers = container->getCurrentControllers();

    QCOMPARE(controllers.size(), 4);
    TestHotplugI2cCtrlCommonInfo* ctrlI1 = static_cast<TestHotplugI2cCtrlCommonInfo*>(controllers[getChannelMName("IL1")].m_commonController.get());
    QCOMPARE(ctrlI1->getMuxChannel(), 1);
    TestHotplugI2cCtrlCommonInfo* ctrlI2 = static_cast<TestHotplugI2cCtrlCommonInfo*>(controllers[getChannelMName("IL2")].m_commonController.get());
    QCOMPARE(ctrlI2->getMuxChannel(), 2);
    TestHotplugI2cCtrlCommonInfo* ctrlI3 = static_cast<TestHotplugI2cCtrlCommonInfo*>(controllers[getChannelMName("IL3")].m_commonController.get());
    QCOMPARE(ctrlI3->getMuxChannel(), 3);
    TestHotplugI2cCtrlCommonInfo* ctrlIAux = static_cast<TestHotplugI2cCtrlCommonInfo*>(controllers[getChannelMName("IAUX")].m_commonController.get());
    QCOMPARE(ctrlIAux->getMuxChannel(), 4);
    QVERIFY(controllers.contains(getChannelMName("IL1")));
    QVERIFY(controllers.contains(getChannelMName("IL2")));
    QVERIFY(controllers.contains(getChannelMName("IL3")));
    QVERIFY(controllers.contains(getChannelMName("IAUX")));
}

void test_hotpluggablecontrollercontainer::addI1ControllerBootloaderActiveCheckSignals()
{
    createServers();
    m_ctrlFactory->simulateBootloaderRunning();
    HotPluggableControllerContainerPtr container = m_mt310s2d->getHotPluggableControllerContainer();
    QSignalSpy spy(container.get(), &HotPluggableControllerContainer::sigControllersChanged);

    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap deviceMap;
    deviceMap.insert("IL1", {"EMOB", cClamp::undefined});
    m_mt310s2d->fireHotplugInterrupt(deviceMap);
    TimeMachineObject::feedEventLoop();

    HotControllerMap controllers = container->getCurrentControllers();
    QCOMPARE(controllers.size(), 0);
    QCOMPARE(spy.count(), 0);

    TimeMachineForTest::getInstance()->processTimers(WaitControllerApplicationStartIssuedByBootloader);
    QCOMPARE(spy.count(), 1);
    controllers = container->getCurrentControllers();
    QCOMPARE(controllers.size(), 1);
    QVERIFY(controllers.contains(getChannelMName("IL1")));
}

void test_hotpluggablecontrollercontainer::addI1I2ControllerApplicationActiveCheckSignals()
{
    createServers();
    m_ctrlFactory->simulateApplicationRunnung();
    HotPluggableControllerContainerPtr container = m_mt310s2d->getHotPluggableControllerContainer();
    QSignalSpy spy(container.get(), &HotPluggableControllerContainer::sigControllersChanged);

    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap deviceMap;
    deviceMap.insert("IL1", {"EMOB", cClamp::undefined});
    deviceMap.insert("IL2", {"EMOB", cClamp::undefined});
    m_mt310s2d->fireHotplugInterrupt(deviceMap);
    TimeMachineObject::feedEventLoop();

    QCOMPARE(spy.count(), 2);
    HotControllerMap controllers = container->getCurrentControllers();
    QCOMPARE(controllers.size(), 2);
    QVERIFY(controllers.contains(getChannelMName("IL1")));
    QVERIFY(controllers.contains(getChannelMName("IL2")));
}

void test_hotpluggablecontrollercontainer::addI1I2ControllerBootloaderActiveCheckSignals()
{
    createServers();
    m_ctrlFactory->simulateBootloaderRunning();
    HotPluggableControllerContainerPtr container = m_mt310s2d->getHotPluggableControllerContainer();
    QSignalSpy spy(container.get(), &HotPluggableControllerContainer::sigControllersChanged);

    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap deviceMap;
    deviceMap.insert("IL1", {"EMOB", cClamp::undefined});
    deviceMap.insert("IL2", {"EMOB", cClamp::undefined});
    m_mt310s2d->fireHotplugInterrupt(deviceMap);
    TimeMachineObject::feedEventLoop();

    QCOMPARE(spy.count(), 0);
    HotControllerMap controllers = container->getCurrentControllers();
    QCOMPARE(controllers.size(), 0);

    TimeMachineForTest::getInstance()->processTimers(WaitControllerApplicationStartIssuedByBootloader);
    QCOMPARE(spy.count(), 2);
    controllers = container->getCurrentControllers();
    QCOMPARE(controllers.size(), 2);
    QVERIFY(controllers.contains(getChannelMName("IL1")));
    QVERIFY(controllers.contains(getChannelMName("IL2")));
}

void test_hotpluggablecontrollercontainer::addI1ControllerBootloaderActiveAndRemoveBeforeStartApplicationFinish()
{
    createServers();
    m_ctrlFactory->simulateBootloaderRunning();
    HotPluggableControllerContainerPtr container = m_mt310s2d->getHotPluggableControllerContainer();
    QSignalSpy spy(container.get(), &HotPluggableControllerContainer::sigControllersChanged);

    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap deviceMap;
    deviceMap.insert("IL1", {"EMOB", cClamp::undefined});
    m_mt310s2d->fireHotplugInterrupt(deviceMap);
    TimeMachineObject::feedEventLoop();

    QCOMPARE(spy.count(), 0);
    TimeMachineForTest::getInstance()->processTimers(WaitControllerApplicationStartIssuedByBootloader/2);
    QCOMPARE(spy.count(), 0);

    deviceMap.clear();
    m_mt310s2d->fireHotplugInterrupt(deviceMap);
    TimeMachineObject::feedEventLoop();

    TimeMachineForTest::getInstance()->processTimers(WaitControllerApplicationStartIssuedByBootloader);
    QCOMPARE(spy.count(), 0);
    HotControllerMap controllers = container->getCurrentControllers();
    QCOMPARE(controllers.size(), 0);
}

void test_hotpluggablecontrollercontainer::addI1ControllerBootloaderActiveAndAddI2ControllerBeforeI1StartApplicationFinish()
{
    createServers();
    m_ctrlFactory->simulateBootloaderRunning();
    HotPluggableControllerContainerPtr container = m_mt310s2d->getHotPluggableControllerContainer();
    QSignalSpy spy(container.get(), &HotPluggableControllerContainer::sigControllersChanged);

    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap deviceMap;
    deviceMap.insert("IL1", {"EMOB", cClamp::undefined});
    m_mt310s2d->fireHotplugInterrupt(deviceMap);
    TimeMachineObject::feedEventLoop();
    QCOMPARE(spy.count(), 0);
    
    HotControllerMap controllers = container->getCurrentControllers();
    QCOMPARE(controllers.size(), 0);

    TimeMachineForTest::getInstance()->processTimers(WaitControllerApplicationStartIssuedByBootloader/2); // 0.5
    deviceMap.insert("IL2", {"EMOB", cClamp::undefined});
    m_mt310s2d->fireHotplugInterrupt(deviceMap);
    TimeMachineObject::feedEventLoop();
    QCOMPARE(spy.count(), 0);
    controllers = container->getCurrentControllers();
    QCOMPARE(controllers.size(), 0);

    TimeMachineForTest::getInstance()->processTimers(WaitControllerApplicationStartIssuedByBootloader/2); // 1
    QCOMPARE(spy.count(), 1);
    controllers = container->getCurrentControllers();
    QCOMPARE(controllers.size(), 1);

    TimeMachineForTest::getInstance()->processTimers(WaitControllerApplicationStartIssuedByBootloader/2); // 1.5
    QCOMPARE(spy.count(), 2);
    controllers = container->getCurrentControllers();
    QCOMPARE(controllers.size(), 2);

    QVERIFY(controllers.contains(getChannelMName("IL1")));
    QVERIFY(controllers.contains(getChannelMName("IL2")));
}

void test_hotpluggablecontrollercontainer::clampControllerSequence()
{
    createServers();
    HotPluggableControllerContainerPtr container = m_mt310s2d->getHotPluggableControllerContainer();
    QSignalSpy spy(container.get(), &HotPluggableControllerContainer::sigControllersChanged);

    // add clamp only IL1
    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap deviceMap;
    deviceMap.insert("IL1", {"", cClamp::CL1000A});
    m_mt310s2d->fireHotplugInterrupt(deviceMap);
    TimeMachineObject::feedEventLoop();

    QCOMPARE(spy.count(), 0);
    HotControllerMap controllers = container->getCurrentControllers();
    QCOMPARE(controllers.size(), 0);
    controllers.clear();

    // add emob to clamp IL2
    deviceMap.insert("IL2", {"Emob", cClamp::CL1000A});
    m_mt310s2d->fireHotplugInterrupt(deviceMap);
    TimeMachineObject::feedEventLoop();
    QCOMPARE(spy.count(), 1);
    spy.clear();
    controllers = container->getCurrentControllers();
    QCOMPARE(controllers.size(), 1); // IL1 clamp only / IL2 with controller added
    QVERIFY(controllers.contains(getChannelMName("IL2")));
    controllers.clear();

    // remove clamp IL1
    deviceMap.remove("IL1");
    m_mt310s2d->fireHotplugInterrupt(deviceMap);
    TimeMachineObject::feedEventLoop();
    QCOMPARE(spy.count(), 0);
    controllers = container->getCurrentControllers();
    QCOMPARE(controllers.size(), 1);
    QVERIFY(controllers.contains(getChannelMName("IL2")));
    controllers.clear();

    // remove all
    deviceMap.clear();
    m_mt310s2d->fireHotplugInterrupt(deviceMap);
    TimeMachineObject::feedEventLoop();
    QCOMPARE(spy.count(), 1);
    spy.clear();
    controllers = container->getCurrentControllers();
    QCOMPARE(controllers.size(), 0);
    controllers.clear();

    // add clamp IL1 & emob only IL2
    deviceMap.insert("IL1", {"", cClamp::CL1000A});
    deviceMap.insert("IL2", {"Emob", cClamp::undefined});
    m_mt310s2d->fireHotplugInterrupt(deviceMap);
    TimeMachineObject::feedEventLoop();
    QCOMPARE(spy.count(), 1);
    controllers = container->getCurrentControllers();
    QCOMPARE(controllers.size(), 1);
    QVERIFY(controllers.contains(getChannelMName("IL2")));
    controllers.clear();
}

void test_hotpluggablecontrollercontainer::addI1ControllerNotRespondingThenApplicationRunning()
{
    // Cold boot: EMOB bootloader has left on its own, application not yet up
    createServers();
    m_ctrlFactory->simulateControllerNotResponding();
    HotPluggableControllerContainerPtr container = m_mt310s2d->getHotPluggableControllerContainer();
    QSignalSpy spy(container.get(), &HotPluggableControllerContainer::sigControllersChanged);

    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap deviceMap;
    deviceMap.insert("IL1", {"EMOB", cClamp::undefined});
    m_mt310s2d->fireHotplugInterrupt(deviceMap);
    TimeMachineObject::feedEventLoop();
    QCOMPARE(spy.count(), 0);
    QCOMPARE(container->getCurrentControllers().size(), 0);

    TimeMachineForTest::getInstance()->processTimers(EmobProbeRetryTimeoutMs/2);
    QCOMPARE(spy.count(), 0);
    QCOMPARE(container->getCurrentControllers().size(), 0);

    m_ctrlFactory->simulateApplicationRunnung();
    TimeMachineForTest::getInstance()->processTimers(EmobProbeRetryIntervalMs);
    QCOMPARE(spy.count(), 1);
    HotControllerMap controllers = container->getCurrentControllers();
    QCOMPARE(controllers.size(), 1);
    QVERIFY(controllers.contains(getChannelMName("IL1")));
}

void test_hotpluggablecontrollercontainer::addI1ControllerNotRespondingThenBootloaderRunning()
{
    createServers();
    m_ctrlFactory->simulateControllerNotResponding();
    HotPluggableControllerContainerPtr container = m_mt310s2d->getHotPluggableControllerContainer();
    QSignalSpy spy(container.get(), &HotPluggableControllerContainer::sigControllersChanged);

    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap deviceMap;
    deviceMap.insert("IL1", {"EMOB", cClamp::undefined});
    m_mt310s2d->fireHotplugInterrupt(deviceMap);
    TimeMachineObject::feedEventLoop();
    TimeMachineForTest::getInstance()->processTimers(EmobProbeRetryIntervalMs*2);
    QCOMPARE(spy.count(), 0);

    m_ctrlFactory->simulateBootloaderRunning();
    TimeMachineForTest::getInstance()->processTimers(EmobProbeRetryIntervalMs);
    QCOMPARE(spy.count(), 0); // bootloader stopped - wait for application

    TimeMachineForTest::getInstance()->processTimers(WaitControllerApplicationStartIssuedByBootloader);
    QCOMPARE(spy.count(), 1);
    HotControllerMap controllers = container->getCurrentControllers();
    QCOMPARE(controllers.size(), 1);
    QVERIFY(controllers.contains(getChannelMName("IL1")));
}

void test_hotpluggablecontrollercontainer::addI1ControllerNeverRespondingAssumesClampOnly()
{
    createServers();
    m_ctrlFactory->simulateControllerNotResponding();
    HotPluggableControllerContainerPtr container = m_mt310s2d->getHotPluggableControllerContainer();
    QSignalSpy spy(container.get(), &HotPluggableControllerContainer::sigControllersChanged);

    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap deviceMap;
    deviceMap.insert("IL1", {"EMOB", cClamp::undefined});
    m_mt310s2d->fireHotplugInterrupt(deviceMap);
    TimeMachineObject::feedEventLoop();
    TimeMachineForTest::getInstance()->processTimers(EmobProbeRetryTimeoutMs + EmobProbeRetryIntervalMs);
    QCOMPARE(spy.count(), 0);

    // retries are over: clamp only - no more probes
    m_ctrlFactory->simulateApplicationRunnung();
    TimeMachineForTest::getInstance()->processTimers(EmobProbeRetryTimeoutMs);
    QCOMPARE(spy.count(), 0);
    QCOMPARE(container->getCurrentControllers().size(), 0);
}

void test_hotpluggablecontrollercontainer::addI1ControllerNotRespondingAndRemoveDuringRetry()
{
    createServers();
    m_ctrlFactory->simulateControllerNotResponding();
    HotPluggableControllerContainerPtr container = m_mt310s2d->getHotPluggableControllerContainer();
    QSignalSpy spy(container.get(), &HotPluggableControllerContainer::sigControllersChanged);

    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap deviceMap;
    deviceMap.insert("IL1", {"EMOB", cClamp::undefined});
    m_mt310s2d->fireHotplugInterrupt(deviceMap);
    TimeMachineObject::feedEventLoop();
    TimeMachineForTest::getInstance()->processTimers(EmobProbeRetryIntervalMs*2);

    deviceMap.clear();
    m_mt310s2d->fireHotplugInterrupt(deviceMap);
    TimeMachineObject::feedEventLoop();

    m_ctrlFactory->simulateApplicationRunnung();
    TimeMachineForTest::getInstance()->processTimers(EmobProbeRetryTimeoutMs);
    QCOMPARE(spy.count(), 0);
    QCOMPARE(container->getCurrentControllers().size(), 0);
}

quint16 test_hotpluggablecontrollercontainer::getChannelPlugMask(const QString &channelAlias)
{
    const SenseSystem::cChannelSettings* channelSettings = m_senseSettings->findChannelSettingByAlias1(channelAlias);
    return (1<<channelSettings->m_nPluggedBit);
}

QString test_hotpluggablecontrollercontainer::getChannelMName(const QString &channelAlias)
{
    const SenseSystem::cChannelSettings* channelSettings = m_senseSettings->findChannelSettingByAlias1(channelAlias);
    return channelSettings->m_nameMx;
}

quint8 test_hotpluggablecontrollercontainer::getChannelMuxChannel(const QString &channelAlias)
{
    const SenseSystem::cChannelSettings* channelSettings = m_senseSettings->findChannelSettingByAlias1(channelAlias);
    return channelSettings->m_nMuxChannelNo;
}

void test_hotpluggablecontrollercontainer::createServers()
{
    m_mt310s2d = std::make_unique<MockMt310s2d>(m_ctrlFactory, m_tcpNetworkFactory, "mt310s2d");
    TimeMachineObject::feedEventLoop();
}
