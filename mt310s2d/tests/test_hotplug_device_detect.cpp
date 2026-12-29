#include "test_hotplug_device_detect.h"
#include "mockeepromdevice.h"
#include "mockeepromi2cfactory.h"
#include "mockmt310s2d.h"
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
    m_eepromFactory = std::make_shared<MockEepromI2cFactory>();
    connect(&m_configReader, &Zera::XMLConfig::cReader::valueChanged,
            m_i2cSettings.get(), &I2cSettings::configXMLInfo);
    connect(&m_configReader, &Zera::XMLConfig::cReader::valueChanged,
            m_senseSettings.get(), &cSenseSettings::configXMLInfo);
    SettingsContainer::TServiceConfig config = SettingsContainer::getServiceConfig(serviceNameForAlternateDevice);
    m_configReader.loadXMLFile(QStringLiteral(CONFIG_SOURCES_MT310S2D) + "/" + config.xmlFileName);
}

void test_hotplug_device_detect::cleanup()
{
    TimeMachineObject::feedEventLoop();
    ControllerPersitentData::cleanupPersitentData();
    MockEepromDevice::cleanAll();
}

void test_hotplug_device_detect::noDevices()
{
    QStringList muxValue = MTxxxs2HotplugDeviceDetect::getI2cMuxerValues(m_ctrlFactory, m_eepromFactory, m_i2cSettings, m_senseSettings);
    QCOMPARE(muxValue.size(), 0);
}

void test_hotplug_device_detect::invalidClamp()
{
    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap deviceMap;
    deviceMap.insert("IL1", {"", ClampTypeBasics::ClampTypes(-1)});
    MockMt310s2d::setHotplugDevices(deviceMap, m_senseSettings, m_i2cSettings);
    TimeMachineObject::feedEventLoop();

    QStringList muxValue = MTxxxs2HotplugDeviceDetect::getI2cMuxerValues(m_ctrlFactory, m_eepromFactory, m_i2cSettings, m_senseSettings);
    QCOMPARE(muxValue.size(), 1);
    QVERIFY(muxValue.contains("0x09"));
}

void test_hotplug_device_detect::clampI1()
{
    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap deviceMap;
    deviceMap.insert("IL1", {"", ClampTypeBasics::CL120A});
    MockMt310s2d::setHotplugDevices(deviceMap, m_senseSettings, m_i2cSettings);
    TimeMachineObject::feedEventLoop();

    QStringList muxValue = MTxxxs2HotplugDeviceDetect::getI2cMuxerValues(m_ctrlFactory, m_eepromFactory, m_i2cSettings, m_senseSettings);
    QCOMPARE(muxValue.size(), 0);
}

void test_hotplug_device_detect::clampI1I2()
{
    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap deviceMap;
    deviceMap.insert("IL1", {"", ClampTypeBasics::CL120A});
    deviceMap.insert("IL2", {"", ClampTypeBasics::CL120A});
    MockMt310s2d::setHotplugDevices(deviceMap, m_senseSettings, m_i2cSettings);
    TimeMachineObject::feedEventLoop();

    QStringList muxValue = MTxxxs2HotplugDeviceDetect::getI2cMuxerValues(m_ctrlFactory, m_eepromFactory, m_i2cSettings, m_senseSettings);
    QCOMPARE(muxValue.size(), 0);
}

void test_hotplug_device_detect::emobI3IAux()
{
    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap deviceMap;
    deviceMap.insert("IL3", {"EMOB", ClampTypeBasics::EMOB32});
    deviceMap.insert("IAUX", {"EMOB", ClampTypeBasics::EMOB200DC});
    MockMt310s2d::setHotplugDevices(deviceMap, m_senseSettings, m_i2cSettings);
    TimeMachineObject::feedEventLoop();

    QStringList muxValue = MTxxxs2HotplugDeviceDetect::getI2cMuxerValues(m_ctrlFactory, m_eepromFactory, m_i2cSettings, m_senseSettings);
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
    MockMt310s2d::setHotplugDevices(deviceMap, m_senseSettings, m_i2cSettings);
    TimeMachineObject::feedEventLoop();

    QStringList muxValue = MTxxxs2HotplugDeviceDetect::getI2cMuxerValues(m_ctrlFactory, m_eepromFactory, m_i2cSettings, m_senseSettings);
    QCOMPARE(muxValue.size(), 2);
    QVERIFY(muxValue.contains("0x0B"));
    QVERIFY(muxValue.contains("0x0C"));
}

void test_hotplug_device_detect::emobI3650eIAux()
{
    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap deviceMap;
    deviceMap.insert("IL3", {"EMOB", ClampTypeBasics::EMOB32});
    deviceMap.insert("IAUX", {"Mt650e", ClampTypeBasics::undefined});
    MockMt310s2d::setHotplugDevices(deviceMap, m_senseSettings, m_i2cSettings);
    TimeMachineObject::feedEventLoop();

    QStringList muxValue = MTxxxs2HotplugDeviceDetect::getI2cMuxerValues(m_ctrlFactory, m_eepromFactory, m_i2cSettings, m_senseSettings);
    QCOMPARE(muxValue.size(), 2);
    QVERIFY(muxValue.contains("0x0B"));
    QVERIFY(muxValue.contains("0x0C"));
}
