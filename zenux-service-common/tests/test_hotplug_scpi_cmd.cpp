#include "test_hotplug_scpi_cmd.h"
#include "testfactoryi2cctrl.h"
#include <mocktcpnetworkfactory.h>
#include "proxy.h"
#include "reply.h"
#include "controllerpersitentdata.h"
#include "emobdefinitions.h"
#include "mocki2cctrlemob.h"
#include <timemachineobject.h>
#include <timerfactoryqtfortest.h>
#include <QSignalSpy>
#include <QTest>

QTEST_MAIN(test_hotplug_scpi_cmd)

void test_hotplug_scpi_cmd::initTestCase()
{
    qputenv("QT_FATAL_CRITICALS", "1");
    TimerFactoryQtForTest::enableTest();
    m_tcpNetworkFactory = VeinTcp::MockTcpNetworkFactory::create();
    m_resman = std::make_unique<ResmanRunFacade>(m_tcpNetworkFactory);
}

void test_hotplug_scpi_cmd::init()
{
    setupServers();
}

void test_hotplug_scpi_cmd::cleanup()
{
    m_pcbIFace = nullptr;
    m_proxyClient = nullptr;
    m_mt310s2d = nullptr;
    TimeMachineObject::feedEventLoop();
    ControllerPersitentData::cleanupPersitentData();
}

void test_hotplug_scpi_cmd::readErrorStatusNoParamNoEmob()
{
    QSignalSpy responseSpy(m_pcbIFace.get(), &AbstractServerInterface::serverAnswer);

    int msgNr = m_pcbIFace->scpiCommand("SYSTEM:EMOB:ERROR?");
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(nack));
    QCOMPARE(responseSpy[0][2], QVariant("nak"));
}

void test_hotplug_scpi_cmd::readErrorStatusNoParamEmobIAUX()
{
    m_mt310s2d->addStandardEmobControllers(QStringList() << "IAUX");
    QSignalSpy responseSpy(m_pcbIFace.get(), &AbstractServerInterface::serverAnswer);

    int msgNr = m_pcbIFace->scpiCommand("SYSTEM:EMOB:ERROR?");
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(ack));
    QCOMPARE(responseSpy[0][2], QVariant((1<<en_Instrument_Error_Status::Instrument_ErrorStatus_Cable_Error)));
}

void test_hotplug_scpi_cmd::readErrorStatusIAUXEmobI3IAUX()
{
    m_mt310s2d->addStandardEmobControllers(QStringList() << "IL3" << "IAUX");
    QSignalSpy responseSpy(m_pcbIFace.get(), &AbstractServerInterface::serverAnswer);

    int msgNr = m_pcbIFace->scpiCommand("SYSTEM:EMOB:ERROR? m7;");
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(ack));
    QCOMPARE(responseSpy[0][2], QVariant((1<<en_Instrument_Error_Status::Instrument_ErrorStatus_Cable_Error)));
}

void test_hotplug_scpi_cmd::readErrorStatusI3EmobIAUX()
{
    m_mt310s2d->addStandardEmobControllers(QStringList() << "IAUX");

    QSignalSpy responseSpy(m_pcbIFace.get(), &AbstractServerInterface::serverAnswer);

    int msgNr = m_pcbIFace->scpiCommand("SYSTEM:EMOB:ERROR? m5;");
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(nack));
    QCOMPARE(responseSpy[0][2], QVariant("nak"));
}

void test_hotplug_scpi_cmd::clearErrorStatusNoParamNoEmob()
{
    QSignalSpy responseSpy(m_pcbIFace.get(), &AbstractServerInterface::serverAnswer);

    int msgNr = m_pcbIFace->scpiCommand("SYSTEM:EMOB:CLEARERROR;");
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(nack));
    QCOMPARE(responseSpy[0][2], QVariant("nak"));
}

void test_hotplug_scpi_cmd::clearErrorStatusNoParamEmobIAUX()
{
    m_mt310s2d->addStandardEmobControllers(QStringList() << "IAUX");
    QSignalSpy responseSpy(m_pcbIFace.get(), &AbstractServerInterface::serverAnswer);

    int msgNr = m_pcbIFace->scpiCommand("SYSTEM:EMOB:CLEARERROR;");
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(ack));
    QCOMPARE(responseSpy[0][2], QVariant("ack"));
}

void test_hotplug_scpi_cmd::clearErrorStatusIAUXEmobI3IAUX()
{
    m_mt310s2d->addStandardEmobControllers(QStringList() << "IL3" << "IAUX");
    QSignalSpy responseSpy(m_pcbIFace.get(), &AbstractServerInterface::serverAnswer);

    int msgNr = m_pcbIFace->scpiCommand("SYSTEM:EMOB:CLEARERROR m7;");
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(ack));
    QCOMPARE(responseSpy[0][2], QVariant("ack"));
}

void test_hotplug_scpi_cmd::clearErrorStatusI3EmobIAUX()
{
    m_mt310s2d->addStandardEmobControllers(QStringList() << "IAUX");

    QSignalSpy responseSpy(m_pcbIFace.get(), &AbstractServerInterface::serverAnswer);

    int msgNr = m_pcbIFace->scpiCommand("SYSTEM:EMOB:CLEARERROR m5;");
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(nack));
    QCOMPARE(responseSpy[0][2], QVariant("nak"));
}

void test_hotplug_scpi_cmd::readDataEmobIL1()
{
    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap infoMap;
    infoMap.insert("IL1", {"EMOB_MOCK-00V00", ClampTypeBasics::undefined});
    m_mt310s2d->fireHotplugInterrupt(infoMap);
    TimeMachineObject::feedEventLoop();

    QSignalSpy responseSpy(m_pcbIFace.get(), &AbstractServerInterface::serverAnswer);
    int msgNr = m_pcbIFace->scpiCommand("SYSTEM:EMOB:READDATA? m3;");
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(ack));
    QByteArray received = HotplugControllerInterface::decodeHexString(responseSpy[0][2].toString());
    QCOMPARE(received, MockI2cCtrlEMOB::getDefaultExchangeData());
}

void test_hotplug_scpi_cmd::readDataEmobIL1MissingParam()
{
    QSignalSpy responseSpy(m_pcbIFace.get(), &AbstractServerInterface::serverAnswer);
    int msgNr = m_pcbIFace->scpiCommand("SYSTEM:EMOB:READDATA?");
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(nack));
    QCOMPARE(responseSpy[0][2], QVariant("nak"));
}

void test_hotplug_scpi_cmd::readDataEmobIL1NotAvail()
{
    QSignalSpy responseSpy(m_pcbIFace.get(), &AbstractServerInterface::serverAnswer);
    int msgNr = m_pcbIFace->scpiCommand("SYSTEM:EMOB:READDATA? m3;");
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(nack));
    QCOMPARE(responseSpy[0][2], QVariant("nak"));
}

void test_hotplug_scpi_cmd::writeDataEmobIL1Id1()
{
    const QString channelAlias = "IL1";
    constexpr int otherEMOBId = 1;
    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap infoMap;
    infoMap.insert(channelAlias, {"EMOB_MOCK-00V00", ClampTypeBasics::undefined});
    m_mt310s2d->fireHotplugInterrupt(infoMap);
    TimeMachineObject::feedEventLoop();

    QByteArray emobExchangeData = createTestEmobExchangeData();
    QSignalSpy responseSpy(m_pcbIFace.get(), &AbstractServerInterface::serverAnswer);
    QString scpiCmd = QString("SYSTEM:EMOB:WRITEDATA m3;%1;%2;").
                      arg(otherEMOBId).
                      arg(HotplugControllerInterface::encodeDataToHex(emobExchangeData).join(","));
    int msgNr = m_pcbIFace->scpiCommand(scpiCmd);
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(ack));
    QCOMPARE(responseSpy[0][2], QVariant("ack"));
    int muxChannel = m_mt310s2d->getSenseSettings()->findChannelSettingByAlias1(channelAlias)->m_nMuxChannelNo;
    QCOMPARE(ControllerPersitentData::getData().m_hotpluggedDevices[muxChannel].emobDataReceived[otherEMOBId], emobExchangeData);
}

void test_hotplug_scpi_cmd::writeDataEmobIL1Id1Empty()
{
    const QString channelAlias = "IL1";
    constexpr int otherEMOBId = 1;
    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap infoMap;
    infoMap.insert(channelAlias, {"EMOB_MOCK-00V00", ClampTypeBasics::undefined});
    m_mt310s2d->fireHotplugInterrupt(infoMap);
    TimeMachineObject::feedEventLoop();

    QSignalSpy responseSpy(m_pcbIFace.get(), &AbstractServerInterface::serverAnswer);
    QString scpiCmd = QString("SYSTEM:EMOB:WRITEDATA m3;%1;").arg(otherEMOBId);
    int msgNr = m_pcbIFace->scpiCommand(scpiCmd);
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(ack));
    QCOMPARE(responseSpy[0][2], QVariant("ack"));
    int muxChannel = m_mt310s2d->getSenseSettings()->findChannelSettingByAlias1(channelAlias)->m_nMuxChannelNo;
    QCOMPARE(ControllerPersitentData::getData().m_hotpluggedDevices[muxChannel].emobDataReceived[otherEMOBId], QByteArray());
}

void test_hotplug_scpi_cmd::writeDataEmobIL1Id1EmptyDoubleSemicolon()
{
    const QString channelAlias = "IL1";
    constexpr int otherEMOBId = 1;
    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap infoMap;
    infoMap.insert(channelAlias, {"EMOB_MOCK-00V00", ClampTypeBasics::undefined});
    m_mt310s2d->fireHotplugInterrupt(infoMap);
    TimeMachineObject::feedEventLoop();

    QSignalSpy responseSpy(m_pcbIFace.get(), &AbstractServerInterface::serverAnswer);
    QString scpiCmd = QString("SYSTEM:EMOB:WRITEDATA m3;%1;;").arg(otherEMOBId);
    int msgNr = m_pcbIFace->scpiCommand(scpiCmd);
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(ack));
    QCOMPARE(responseSpy[0][2], QVariant("ack"));
    int muxChannel = m_mt310s2d->getSenseSettings()->findChannelSettingByAlias1(channelAlias)->m_nMuxChannelNo;
    QCOMPARE(ControllerPersitentData::getData().m_hotpluggedDevices[muxChannel].emobDataReceived[otherEMOBId], QByteArray());
}

void test_hotplug_scpi_cmd::writeDataEmobIL1Id3()
{
    const QString channelAlias = "IL1";
    constexpr int otherEMOBId = 3;
    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap infoMap;
    infoMap.insert(channelAlias, {"EMOB_MOCK-00V00", ClampTypeBasics::undefined});
    m_mt310s2d->fireHotplugInterrupt(infoMap);
    TimeMachineObject::feedEventLoop();

    QByteArray emobExchangeData = createTestEmobExchangeData();
    QSignalSpy responseSpy(m_pcbIFace.get(), &AbstractServerInterface::serverAnswer);
    QString scpiCmd = QString("SYSTEM:EMOB:WRITEDATA m3;%1;%2;").
                      arg(otherEMOBId).
                      arg(HotplugControllerInterface::encodeDataToHex(emobExchangeData).join(","));
    int msgNr = m_pcbIFace->scpiCommand(scpiCmd);
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(ack));
    QCOMPARE(responseSpy[0][2], QVariant("ack"));
    int muxChannel = m_mt310s2d->getSenseSettings()->findChannelSettingByAlias1(channelAlias)->m_nMuxChannelNo;
    QCOMPARE(ControllerPersitentData::getData().m_hotpluggedDevices[muxChannel].emobDataReceived[otherEMOBId], emobExchangeData);
}

void test_hotplug_scpi_cmd::writeDataEmobIL1Id4Invalid()
{
    const QString channelAlias = "IL1";
    constexpr int otherEMOBId = 4;
    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap infoMap;
    infoMap.insert(channelAlias, {"EMOB_MOCK-00V00", ClampTypeBasics::undefined});
    m_mt310s2d->fireHotplugInterrupt(infoMap);
    TimeMachineObject::feedEventLoop();

    QByteArray emobExchangeData = createTestEmobExchangeData();
    QSignalSpy responseSpy(m_pcbIFace.get(), &AbstractServerInterface::serverAnswer);
    QString scpiCmd = QString("SYSTEM:EMOB:WRITEDATA m3;%1;%2;").
                      arg(otherEMOBId).
                      arg(HotplugControllerInterface::encodeDataToHex(emobExchangeData).join(","));
    int msgNr = m_pcbIFace->scpiCommand(scpiCmd);
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(nack));
    QCOMPARE(responseSpy[0][2], QVariant("nak"));
}

void test_hotplug_scpi_cmd::writeDataEmobMissingParam()
{
    const QString channelAlias = "IL1";
    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap infoMap;
    infoMap.insert(channelAlias, {"EMOB_MOCK-00V00", ClampTypeBasics::undefined});
    m_mt310s2d->fireHotplugInterrupt(infoMap);
    TimeMachineObject::feedEventLoop();

    QSignalSpy responseSpy(m_pcbIFace.get(), &AbstractServerInterface::serverAnswer);
    int msgNr = m_pcbIFace->scpiCommand("SYSTEM:EMOB:WRITEDATA;");
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(nack));
    QCOMPARE(responseSpy[0][2], QVariant("nak"));

    responseSpy.clear();
    msgNr = m_pcbIFace->scpiCommand("SYSTEM:EMOB:WRITEDATA m3;");
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(nack));
    QCOMPARE(responseSpy[0][2], QVariant("nak"));

    responseSpy.clear();
    msgNr = m_pcbIFace->scpiCommand("SYSTEM:EMOB:WRITEDATA m3;1;"); // allowed for device unplugged
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(ack));
    QCOMPARE(responseSpy[0][2], QVariant("ack"));
}

void test_hotplug_scpi_cmd::writeDataEmobIL1NotAvail()
{
    QByteArray emobExchangeData = createTestEmobExchangeData();
    QSignalSpy responseSpy(m_pcbIFace.get(), &AbstractServerInterface::serverAnswer);
    QString scpiCmd = QString("SYSTEM:EMOB:WRITEDATA m3;%1;").arg(HotplugControllerInterface::encodeDataToHex(emobExchangeData).join(","));
    int msgNr = m_pcbIFace->scpiCommand(scpiCmd);
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(nack));
    QCOMPARE(responseSpy[0][2], QVariant("nak"));
}

void test_hotplug_scpi_cmd::switchEmobDischargeOnIL1WithWithoutParam()
{
    const QString channelAlias = "IL1";
    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap infoMap;
    infoMap.insert(channelAlias, {"EMOB_MOCK-00V00", ClampTypeBasics::undefined});
    m_mt310s2d->fireHotplugInterrupt(infoMap);
    TimeMachineObject::feedEventLoop();

    QSignalSpy responseSpy(m_pcbIFace.get(), &AbstractServerInterface::serverAnswer);
    int msgNr = m_pcbIFace->scpiCommand("SYSTEM:EMOB:ONDISCHARGE;");
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(ack));
    QCOMPARE(responseSpy[0][2], QVariant("ack"));

    responseSpy.clear();
    msgNr = m_pcbIFace->scpiCommand("SYSTEM:EMOB:ONDISCHARGE m3;");
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(ack));
    QCOMPARE(responseSpy[0][2], QVariant("ack"));
}

void test_hotplug_scpi_cmd::switchEmobDischargeOnIL1NotAvail()
{
    QSignalSpy responseSpy(m_pcbIFace.get(), &AbstractServerInterface::serverAnswer);
    int msgNr = m_pcbIFace->scpiCommand("SYSTEM:EMOB:ONDISCHARGE;");
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(nack));
    QCOMPARE(responseSpy[0][2], QVariant("nak"));

    responseSpy.clear();
    msgNr = m_pcbIFace->scpiCommand("SYSTEM:EMOB:ONDISCHARGE m3;");
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(nack));
    QCOMPARE(responseSpy[0][2], QVariant("nak"));
}

void test_hotplug_scpi_cmd::switchEmobDischargeOffIL1WithWithoutParam()
{
    const QString channelAlias = "IL1";
    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap infoMap;
    infoMap.insert(channelAlias, {"EMOB_MOCK-00V00", ClampTypeBasics::undefined});
    m_mt310s2d->fireHotplugInterrupt(infoMap);
    TimeMachineObject::feedEventLoop();

    QSignalSpy responseSpy(m_pcbIFace.get(), &AbstractServerInterface::serverAnswer);
    int msgNr = m_pcbIFace->scpiCommand("SYSTEM:EMOB:OFFDISCHARGE;");
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(ack));
    QCOMPARE(responseSpy[0][2], QVariant("ack"));

    responseSpy.clear();
    msgNr = m_pcbIFace->scpiCommand("SYSTEM:EMOB:OFFDISCHARGE m3;");
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(ack));
    QCOMPARE(responseSpy[0][2], QVariant("ack"));
}

void test_hotplug_scpi_cmd::switchEmobDischargeOffIL1NotAvail()
{
    QSignalSpy responseSpy(m_pcbIFace.get(), &AbstractServerInterface::serverAnswer);
    int msgNr = m_pcbIFace->scpiCommand("SYSTEM:EMOB:ONDISCHARGE;");
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(nack));
    QCOMPARE(responseSpy[0][2], QVariant("nak"));

    responseSpy.clear();
    msgNr = m_pcbIFace->scpiCommand("SYSTEM:EMOB:ONDISCHARGE m3;");
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(nack));
    QCOMPARE(responseSpy[0][2], QVariant("nak"));
}

void test_hotplug_scpi_cmd::readEmobPruefgroessenIL1WithWithoutParam()
{
    const QString channelAlias = "IL1";
    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap infoMap;
    infoMap.insert(channelAlias, {"EMOB_MOCK-00V00", ClampTypeBasics::undefined});
    m_mt310s2d->fireHotplugInterrupt(infoMap);
    TimeMachineObject::feedEventLoop();

    QSignalSpy responseSpy(m_pcbIFace.get(), &AbstractServerInterface::serverAnswer);
    int msgNr = m_pcbIFace->scpiCommand("SYSTEM:EMOB:PRUEFGROESSENSTATUS?");
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(ack));
    QCOMPARE(responseSpy[0][2], QString::number(1<<bp_Meas_Status_AC_High_Voltage_detected));

    responseSpy.clear();
    msgNr = m_pcbIFace->scpiCommand("SYSTEM:EMOB:PRUEFGROESSENSTATUS? m3;");
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(ack));
    QCOMPARE(responseSpy[0][2], QString::number(1<<bp_Meas_Status_AC_High_Voltage_detected));
}

void test_hotplug_scpi_cmd::readEmobPruefgroessenIL1NotAvail()
{
    QSignalSpy responseSpy(m_pcbIFace.get(), &AbstractServerInterface::serverAnswer);
    int msgNr = m_pcbIFace->scpiCommand("SYSTEM:EMOB:PRUEFGROESSENSTATUS?");
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(nack));
    QCOMPARE(responseSpy[0][2], QVariant("nak"));

    responseSpy.clear();
    msgNr = m_pcbIFace->scpiCommand("SYSTEM:EMOB:PRUEFGROESSENSTATUS? m3;");
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(nack));
    QCOMPARE(responseSpy[0][2], QVariant("nak"));
}

void test_hotplug_scpi_cmd::writeEmobPruefgroessenIL1Fails()
{
    const QString channelAlias = "IL1";
    AbstractMockAllServices::ChannelAliasHotplugDeviceNameMap infoMap;
    infoMap.insert(channelAlias, {"EMOB_MOCK-00V00", ClampTypeBasics::undefined});
    m_mt310s2d->fireHotplugInterrupt(infoMap);
    TimeMachineObject::feedEventLoop();

    QSignalSpy responseSpy(m_pcbIFace.get(), &AbstractServerInterface::serverAnswer);
    int msgNr = m_pcbIFace->scpiCommand("SYSTEM:EMOB:PRUEFGROESSENSTATUS 2;");
    TimeMachineObject::feedEventLoop();

    QCOMPARE(responseSpy.count(), 1);
    QCOMPARE(responseSpy[0][0], QVariant(msgNr));
    QCOMPARE(responseSpy[0][1], QVariant(nack));
    QCOMPARE(responseSpy[0][2], QVariant("nak"));
}

void test_hotplug_scpi_cmd::setupServers()
{
    m_mt310s2d = std::make_unique<MockMt310s2d>(std::make_shared<TestFactoryI2cCtrl>(true), m_tcpNetworkFactory, "mt310s2d");
    TimeMachineObject::feedEventLoop();

    m_proxyClient = Zera::Proxy::getInstance()->getConnectionSmart("127.0.0.1", 6307, m_tcpNetworkFactory);
    m_pcbIFace = std::make_unique<Zera::cPCBInterface>();
    m_pcbIFace->setClientSmart(m_proxyClient);
    Zera::Proxy::getInstance()->startConnectionSmart(m_proxyClient);
    TimeMachineObject::feedEventLoop();
}

QByteArray test_hotplug_scpi_cmd::createTestEmobExchangeData()
{
    QByteArray emobExchangeData;
    emobExchangeData.resize(256);
    for (int i=0; i<emobExchangeData.size(); ++i)
        emobExchangeData[i] = i;
    return emobExchangeData;
}
