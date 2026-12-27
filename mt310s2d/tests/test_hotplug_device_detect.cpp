#include "test_hotplug_device_detect.h"
#include "mtxxxs2hotplugdevicedetect.h"
#include "settingscontainer.h"
#include "controllerpersitentdata.h"
#include <timerfactoryqtfortest.h>
#include <timemachineobject.h>
#include <mocktcpnetworkfactory.h>
#include <QTest>

QTEST_MAIN(test_hotplug_device_detect);

void test_hotplug_device_detect::initTestCase()
{
    qputenv("QT_FATAL_CRITICALS", "1");
    TimerFactoryQtForTest::enableTest();
    m_tcpNetworkFactory = VeinTcp::MockTcpNetworkFactory::create();
    m_resman = std::make_unique<ResmanRunFacade>(m_tcpNetworkFactory);
}

void test_hotplug_device_detect::initTestCase_data()
{
    QTest::addColumn<QString>("serviceNameForAlternateDevice");
    QTest::newRow("MT310s2") << QString("mt310s2d");
    QTest::newRow("MT581s2") << QString("mt581s2d");
}

void test_hotplug_device_detect::init()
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
    createServers();
}

void test_hotplug_device_detect::cleanup()
{
    m_mt310s2d.reset();
    TimeMachineObject::feedEventLoop();
    ControllerPersitentData::cleanupPersitentData();
}

void test_hotplug_device_detect::noDevices()
{
    QStringList muxValue = MTxxxs2HotplugDeviceDetect::getI2cMuxerValues(m_ctrlFactory, m_senseSettings);
    QVERIFY(muxValue.isEmpty());
}

void test_hotplug_device_detect::clampI1()
{
    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap deviceMap;
    deviceMap.insert("IL1", {"", ClampTypeBasics::CL120A});
    m_mt310s2d->fireHotplugInterrupt(deviceMap);
    TimeMachineObject::feedEventLoop();

    QStringList muxValue = MTxxxs2HotplugDeviceDetect::getI2cMuxerValues(m_ctrlFactory, m_senseSettings);
    QCOMPARE(muxValue.size(), 1);
    QCOMPARE(muxValue[0], "0x09");
}

void test_hotplug_device_detect::clampI1I2()
{
    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap deviceMap;
    deviceMap.insert("IL1", {"", ClampTypeBasics::CL120A});
    deviceMap.insert("IL2", {"", ClampTypeBasics::CL120A});
    m_mt310s2d->fireHotplugInterrupt(deviceMap);
    TimeMachineObject::feedEventLoop();

    QStringList muxValue = MTxxxs2HotplugDeviceDetect::getI2cMuxerValues(m_ctrlFactory, m_senseSettings);
    QCOMPARE(muxValue.size(), 2);
    QVERIFY(muxValue.contains("0x09"));
    QVERIFY(muxValue.contains("0x0A"));
}

void test_hotplug_device_detect::emobI3IAux()
{
    m_mt310s2d->addStandardEmobControllers(QStringList() << "IL3" << "IAUX");
    TimeMachineObject::feedEventLoop();

    QStringList muxValue = MTxxxs2HotplugDeviceDetect::getI2cMuxerValues(m_ctrlFactory, m_senseSettings);
    QCOMPARE(muxValue.size(), 2);
    QVERIFY(muxValue.contains("0x0B"));
    QVERIFY(muxValue.contains("0x0C"));
}

void test_hotplug_device_detect::clampI1I2EmobI3IAux()
{
    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap deviceMap;
    deviceMap.insert("IL1", {"", ClampTypeBasics::CL120A});
    deviceMap.insert("IL2", {"", ClampTypeBasics::CL120A});
    deviceMap.insert("IL3", {"EMOB", ClampTypeBasics::EMOB32});
    deviceMap.insert("IAUX", {"EMOB", ClampTypeBasics::EMOB200DC});
    m_mt310s2d->fireHotplugInterrupt(deviceMap);
    TimeMachineObject::feedEventLoop();

    QStringList muxValue = MTxxxs2HotplugDeviceDetect::getI2cMuxerValues(m_ctrlFactory, m_senseSettings);
    QCOMPARE(muxValue.size(), 4);
    QVERIFY(muxValue.contains("0x09"));
    QVERIFY(muxValue.contains("0x0A"));
    QVERIFY(muxValue.contains("0x0B"));
    QVERIFY(muxValue.contains("0x0C"));
}

void test_hotplug_device_detect::createServers()
{
    m_mt310s2d = std::make_unique<MockMt310s2d>(m_ctrlFactory, m_tcpNetworkFactory, "mt310s2d");
    TimeMachineObject::feedEventLoop();
}
