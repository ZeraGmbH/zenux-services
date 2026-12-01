#include "test_notificationcontents.h"
#include "testfactoryi2cctrl.h"
#include "networkconnectioninfo.h"
#include "proxy.h"
#include "zscpi_response_definitions.h"
#include <mocktcpnetworkfactory.h>
#include <timemachineobject.h>
#include <timemachinefortest.h>
#include <timerfactoryqtfortest.h>
#include <QSignalSpy>
#include <QTest>

QTEST_MAIN(test_notificationcontents)

static const NetworkConnectionInfo netInfo("127.0.0.1", 6307);

using namespace Zera;

void test_notificationcontents::initTestCase()
{
    qputenv("QT_FATAL_CRITICALS", "1");
    TimerFactoryQtForTest::enableTest();
    m_tcpNetworkFactory = VeinTcp::MockTcpNetworkFactory::create();
    m_resman = std::make_unique<ResmanRunFacade>(m_tcpNetworkFactory);
}

void test_notificationcontents::init()
{
    setupServers();
    setupClient();
}

void test_notificationcontents::cleanup()
{
    m_pcbInterface = nullptr;
    m_pcbClient = nullptr;
    TimeMachineObject::feedEventLoop();
    m_testServer = nullptr;
    TimeMachineObject::feedEventLoop();
}

static constexpr int notifierId = 42;

void test_notificationcontents::rangeChangeWithoutValue()
{
    m_pcbInterface->registerNotifier("SENSE:m0:RANGE?", notifierId, false);
    TimeMachineObject::feedEventLoop();
    QSignalSpy spy(m_pcbInterface.get(), &AbstractServerInterface::serverAnswer);

    m_pcbInterface->setRange("m0", "8V");
    TimeMachineObject::feedEventLoop();

    QCOMPARE(spy.count(), 2);
    QCOMPARE(spy[0][2].toString(), "Notify:42");
    QCOMPARE(spy[1][2], ZSCPI::scpiAnswer[ZSCPI::ack]);
}

void test_notificationcontents::rangeChangeWithValue()
{
    m_pcbInterface->registerNotifier("SENSE:m0:RANGE?", notifierId, true);
    TimeMachineObject::feedEventLoop();
    QSignalSpy spy(m_pcbInterface.get(), &AbstractServerInterface::serverAnswer);

    m_pcbInterface->setRange("m0", "8V");
    TimeMachineObject::feedEventLoop();

    QCOMPARE(spy.count(), 2);
    QString notificationStr = spy[0][2].toString();
    QCOMPARE(notificationStr, "Notify:42:8V");
}

void test_notificationcontents::rangeSameWithoutValue()
{
    m_pcbInterface->registerNotifier("SENSE:m0:RANGE?", notifierId, false);
    TimeMachineObject::feedEventLoop();
    QSignalSpy spy(m_pcbInterface.get(), &AbstractServerInterface::serverAnswer);

    m_pcbInterface->setRange("m0", "250V");
    TimeMachineObject::feedEventLoop();

    QCOMPARE(spy.count(), 2);
    QCOMPARE(spy[0][2].toString(), "Notify:42");
    QCOMPARE(spy[1][2], ZSCPI::scpiAnswer[ZSCPI::ack]);
}

void test_notificationcontents::rangeSameWithValue()
{
    m_pcbInterface->registerNotifier("SENSE:m0:RANGE?", notifierId, true);
    TimeMachineObject::feedEventLoop();
    QSignalSpy spy(m_pcbInterface.get(), &AbstractServerInterface::serverAnswer);

    m_pcbInterface->setRange("m0", "250V");
    TimeMachineObject::feedEventLoop();

    QCOMPARE(spy.count(), 2);
    QCOMPARE(spy[0][2].toString(), "Notify:42:250V");
    QCOMPARE(spy[1][2], ZSCPI::scpiAnswer[ZSCPI::ack]);
}

void test_notificationcontents::rangesChangeWithoutValue()
{
    m_pcbInterface->registerNotifier("SENSE:m0:RANGE:CATALOG?", notifierId, false);
    TimeMachineObject::feedEventLoop();
    QSignalSpy spy(m_pcbInterface.get(), &AbstractServerInterface::serverAnswer);

    m_pcbInterface->setMMode("ADJ");
    TimeMachineObject::feedEventLoop();

    QCOMPARE(spy.count(), 2);
    // We should make this fail: Why is this send out - there is no change!!!
    QCOMPARE(spy[0][2].toString(), "Notify:42");
    QCOMPARE(spy[1][2], ZSCPI::scpiAnswer[ZSCPI::ack]);
}

void test_notificationcontents::rangesChangeWithValue()
{
    m_pcbInterface->registerNotifier("SENSE:m0:RANGE:CATALOG?", notifierId, true);
    TimeMachineObject::feedEventLoop();
    QSignalSpy spy(m_pcbInterface.get(), &AbstractServerInterface::serverAnswer);

    m_pcbInterface->setMMode("ADJ");
    TimeMachineObject::feedEventLoop();

    QCOMPARE(spy.count(), 2);
    QString notificationStr = spy[0][2].toString();
    // We should make this fail: Why is this send out - there is no change!!!
    QCOMPARE(notificationStr, "Notify:42:250V;8V;100mV");
}

void test_notificationcontents::rangeChangeWithoutValueDelayedRangeIo()
{
    m_pcbInterface->registerNotifier("SENSE:m0:RANGE?", notifierId, false);
    TimeMachineObject::feedEventLoop();
    QSignalSpy spy(m_pcbInterface.get(), &AbstractServerInterface::serverAnswer);

    m_ctrlFactory->setRangeGetSetDelay(1);
    m_pcbInterface->setRange("m0", "8V");
    TimeMachineForTest::getInstance()->processTimers(1);

    QCOMPARE(spy.count(), 2);
    QCOMPARE(spy[0][2].toString(), "Notify:42");
    QCOMPARE(spy[1][2], ZSCPI::scpiAnswer[ZSCPI::ack]);
}

void test_notificationcontents::rangeChangeWithValueDelayedRangeIo()
{
    m_pcbInterface->registerNotifier("SENSE:m0:RANGE?", notifierId, true);
    TimeMachineForTest::getInstance()->processTimers(1);
    QSignalSpy spy(m_pcbInterface.get(), &AbstractServerInterface::serverAnswer);

    m_ctrlFactory->setRangeGetSetDelay(1);
    m_pcbInterface->setRange("m0", "8V");
    TimeMachineForTest::getInstance()->processTimers(1);

    QCOMPARE(spy.count(), 2);
    QString notificationStr = spy[0][2].toString();
    QCOMPARE(notificationStr, "Notify:42:8V");
    QCOMPARE(spy[1][2], ZSCPI::scpiAnswer[ZSCPI::ack]);
}

void test_notificationcontents::setupServers()
{
    TimeMachineForTest::reset();
    m_ctrlFactory = std::make_shared<TestFactoryI2cCtrl>(true);
    m_testServer = std::make_unique<TestServerForSenseInterfaceMtxxxs2>(m_ctrlFactory, m_tcpNetworkFactory);
    TimeMachineObject::feedEventLoop();
}

void test_notificationcontents::setupClient()
{
    m_pcbClient = Zera::Proxy::getInstance()->getConnectionSmart(netInfo, m_tcpNetworkFactory);
    m_pcbInterface = std::make_shared<Zera::cPCBInterface>();
    m_pcbInterface->setClientSmart(m_pcbClient);
    Zera::Proxy::getInstance()->startConnectionSmart(m_pcbClient);
    TimeMachineObject::feedEventLoop();
}
