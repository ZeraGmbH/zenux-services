#include "test_regression_dsp_var.h"
#include "dspvardevicenodeinout.h"
#include "proxy.h"
#include "zdspclient.h"
#include "zscpi_response_definitions.h"
#include "zdspdumpfunctions.h"
#include "testdevicenodedsp.h"
#include "testfactoryzdspsupport.h"
#include "testsingletondevicenodedsp.h"
#include <timemachineobject.h>
#include <timerfactoryqtfortest.h>
#include <mocktcpnetworkfactory.h>
#include <testloghelpers.h>
#include <QDataStream>
#include <QSignalSpy>
#include <QTest>

QTEST_MAIN(test_regression_dsp_var)

static constexpr quint16 dspServerPort = 6310;

void test_regression_dsp_var::initTestCase()
{
    TimerFactoryQtForTest::enableTest();
    m_tcpNetworkFactory = VeinTcp::MockTcpNetworkFactory::create();
    m_resman = std::make_unique<ResmanRunFacade>(m_tcpNetworkFactory);
}

void test_regression_dsp_var::init()
{
    m_zdspSupportFactory = std::make_shared<TestFactoryZdspSupport>();
    m_dspService = std::make_unique<TestZdsp1dForVarAccess>(m_zdspSupportFactory, m_tcpNetworkFactory);
    TimeMachineObject::feedEventLoop();

    m_proxyClient = Zera::Proxy::getInstance()->getConnectionSmart("127.0.0.1", dspServerPort, m_tcpNetworkFactory);
    m_dspIFace = std::make_unique<Zera::cDSPInterface>();
    m_dspIFace->setClientSmart(m_proxyClient);
    Zera::Proxy::getInstance()->startConnectionSmart(m_proxyClient);
    TimeMachineObject::feedEventLoop();
}

void test_regression_dsp_var::cleanup()
{
    m_dspIFace = nullptr;
    TimeMachineObject::feedEventLoop();
    m_proxyClient = nullptr;
    TimeMachineObject::feedEventLoop();

    m_dspService = nullptr;
    TimeMachineObject::feedEventLoop();
    m_zdspSupportFactory = nullptr;
    TimeMachineObject::feedEventLoop();
}

void test_regression_dsp_var::createVariablesAndRead()
{
    DspVarGroupClientInterface* dspVarGroup = m_dspIFace->createVariableGroup("createVariablesAndRead");
    dspVarGroup->addDspVar("Result1", 1, dspDataTypeFloat, moduleLocalSegment);
    dspVarGroup->addDspVar("Result2", 3, dspDataTypeInt, moduleLocalSegment);

    QSignalSpy spyCreate(m_dspIFace.get(), &AbstractServerInterface::serverAnswer);
    m_dspIFace->varList2Dsp();
    TimeMachineObject::feedEventLoop();
    QCOMPARE(spyCreate.count(), 1);
    QCOMPARE(spyCreate[0][2], ZSCPI::scpiAnswer[ZSCPI::ack]);

    QSignalSpy spyRead(m_dspIFace.get(), &AbstractServerInterface::serverAnswer);
    m_dspIFace->dspMemoryRead(dspVarGroup);
    TimeMachineObject::feedEventLoop();
    QCOMPARE(spyRead.count(), 1);
    QCOMPARE(spyRead[0][1], ZSCPI::ack);
    QCOMPARE(spyRead[0][2].toString(), "RESULT1:0;RESULT2:0,0,0;");
}

static constexpr int dm32UserWorkSpaceBase21362 = 0x98180; // stolen from zdspserver.cpp
static constexpr int startAddress = dm32UserWorkSpaceBase21362;
static constexpr int varSize = 4;

void test_regression_dsp_var::createOneVarAndAcquireLimited()
{
    DspVarGroupClientInterface* dspVarGroup = m_dspIFace->createVariableGroup("foo");
    dspVarGroup->addDspVar("Var", 3, dspDataTypeInt, moduleLocalSegment);

    QSignalSpy spyCreate(m_dspIFace.get(), &AbstractServerInterface::serverAnswer);
    m_dspIFace->varList2Dsp();
    TimeMachineObject::feedEventLoop();
    QCOMPARE(spyCreate.count(), 1);
    QCOMPARE(spyCreate[0][2], ZSCPI::scpiAnswer[ZSCPI::ack]);

    m_dspIFace->activateInterface();
    TimeMachineObject::feedEventLoop();

    TestDeviceNodeDspPtr deviceNode = TestSingletonDeviceNodeDsp::getInstancePtrTest();
    QSignalSpy spyDeviceNode(deviceNode.get(), &TestDeviceNodeDsp::sigIoOperation);
    QSignalSpy spyRead(m_dspIFace.get(), &AbstractServerInterface::serverAnswer);
    m_dspIFace->dataAcquisition(dspVarGroup, 1);
    TimeMachineObject::feedEventLoop();

    QCOMPARE(spyDeviceNode.count(), 2);
    QCOMPARE(spyDeviceNode[0][0], "lseek");
    QCOMPARE(spyDeviceNode[0][1].toInt(), startAddress);
    QCOMPARE(spyDeviceNode[1][0], "read");
    QCOMPARE(spyDeviceNode[1][1], "buf");
    QCOMPARE(spyDeviceNode[1][2], 1*varSize);

    QCOMPARE(spyRead.count(), 1);
    QCOMPARE(spyRead[0][1], ZSCPI::ack);
    QCOMPARE(spyRead[0][2], "VAR:0;");
}

void test_regression_dsp_var::createTwoVarsAndAcquireLimited()
{
    DspVarGroupClientInterface* dspVarGroup = m_dspIFace->createVariableGroup("foo");
    dspVarGroup->addDspVar("Var1", 3, dspDataTypeInt, moduleLocalSegment);
    dspVarGroup->addDspVar("Var2", 3, dspDataTypeFloat, moduleLocalSegment);

    QSignalSpy spyCreate(m_dspIFace.get(), &AbstractServerInterface::serverAnswer);
    m_dspIFace->varList2Dsp();
    TimeMachineObject::feedEventLoop();
    QCOMPARE(spyCreate.count(), 1);
    QCOMPARE(spyCreate[0][2], ZSCPI::scpiAnswer[ZSCPI::ack]);

    m_dspIFace->activateInterface();
    TimeMachineObject::feedEventLoop();

    TestDeviceNodeDspPtr deviceNode = TestSingletonDeviceNodeDsp::getInstancePtrTest();
    QSignalSpy spyDeviceNode(deviceNode.get(), &TestDeviceNodeDsp::sigIoOperation);
    QSignalSpy spyRead(m_dspIFace.get(), &AbstractServerInterface::serverAnswer);
    m_dspIFace->dataAcquisition(dspVarGroup, 4);
    TimeMachineObject::feedEventLoop();

    QCOMPARE(spyDeviceNode.count(), 4);
    QCOMPARE(spyDeviceNode[0][0], "lseek");
    QCOMPARE(spyDeviceNode[0][1].toInt(), startAddress);
    QCOMPARE(spyDeviceNode[1][0], "read");
    QCOMPARE(spyDeviceNode[1][1], "buf");
    QCOMPARE(spyDeviceNode[1][2], 3*varSize);
    QCOMPARE(spyDeviceNode[2][0], "lseek");
    QCOMPARE(spyDeviceNode[2][1].toInt(), startAddress + 3);
    QCOMPARE(spyDeviceNode[3][0], "read");
    QCOMPARE(spyDeviceNode[3][1], "buf");
    QCOMPARE(spyDeviceNode[3][2], 1*varSize);

    QCOMPARE(spyRead.count(), 1);
    QCOMPARE(spyRead[0][1], ZSCPI::ack);
    QCOMPARE(spyRead[0][2], "VAR1:0,0,0;VAR2:0;");
}

void test_regression_dsp_var::createOneVarAndAcquireNegativeLimit()
{
    DspVarGroupClientInterface* dspVarGroup = m_dspIFace->createVariableGroup("foo");
    dspVarGroup->addDspVar("Var", 3, dspDataTypeInt, moduleLocalSegment);

    QSignalSpy spyCreate(m_dspIFace.get(), &AbstractServerInterface::serverAnswer);
    m_dspIFace->varList2Dsp();
    TimeMachineObject::feedEventLoop();
    QCOMPARE(spyCreate.count(), 1);
    QCOMPARE(spyCreate[0][2], ZSCPI::scpiAnswer[ZSCPI::ack]);

    m_dspIFace->activateInterface();
    TimeMachineObject::feedEventLoop();

    QSignalSpy spyRead(m_dspIFace.get(), &AbstractServerInterface::serverAnswer);
    m_dspIFace->dataAcquisition(dspVarGroup, -1);
    TimeMachineObject::feedEventLoop();

    QCOMPARE(spyRead.count(), 1);
    QCOMPARE(spyRead[0][1], ZSCPI::ack);
    QCOMPARE(spyRead[0][2], "VAR:0,0,0;");
}

void test_regression_dsp_var::createOneVarAndAcquireLimitAbove()
{
    DspVarGroupClientInterface* dspVarGroup = m_dspIFace->createVariableGroup("foo");
    dspVarGroup->addDspVar("Var", 3, dspDataTypeInt, moduleLocalSegment);

    QSignalSpy spyCreate(m_dspIFace.get(), &AbstractServerInterface::serverAnswer);
    m_dspIFace->varList2Dsp();
    TimeMachineObject::feedEventLoop();
    QCOMPARE(spyCreate.count(), 1);
    QCOMPARE(spyCreate[0][2], ZSCPI::scpiAnswer[ZSCPI::ack]);

    m_dspIFace->activateInterface();
    TimeMachineObject::feedEventLoop();

    QSignalSpy spyRead(m_dspIFace.get(), &AbstractServerInterface::serverAnswer);
    m_dspIFace->dataAcquisition(dspVarGroup, 42);
    TimeMachineObject::feedEventLoop();

    QCOMPARE(spyRead.count(), 1);
    QCOMPARE(spyRead[0][1], ZSCPI::ack);
    QCOMPARE(spyRead[0][2], "VAR:0,0,0;");
}

void test_regression_dsp_var::createOneVarAndAcquireFFFFFFFFAsSignedOrUnsignedInt()
{
    DspVarGroupClientInterface* dspVarGroup = m_dspIFace->createVariableGroup("foo");
    dspVarGroup->addDspVar("Var", 1, dspDataTypeInt, moduleLocalSegment);

    QSignalSpy spyCreate(m_dspIFace.get(), &AbstractServerInterface::serverAnswer);
    m_dspIFace->varList2Dsp();
    TimeMachineObject::feedEventLoop();
    QCOMPARE(spyCreate.count(), 1);
    QCOMPARE(spyCreate[0][2], ZSCPI::scpiAnswer[ZSCPI::ack]);

    m_dspIFace->activateInterface();
    TimeMachineObject::feedEventLoop();

    TestDeviceNodeDspPtr deviceNode = TestSingletonDeviceNodeDsp::getInstancePtrTest();
    TestDeviceNodeDsp::CharArray nextResponse;
    for (int i=0; i<4; i++)
        nextResponse.append(0xFF);
    deviceNode->setNextResponseBytes(nextResponse);
    QSignalSpy spyRead(m_dspIFace.get(), &AbstractServerInterface::serverAnswer);
    m_dspIFace->dataAcquisition(dspVarGroup);
    TimeMachineObject::feedEventLoop();

    QCOMPARE(spyRead.count(), 1);
    QCOMPARE(spyRead[0][1], ZSCPI::ack);
    QCOMPARE(spyRead[0][2], "VAR:4294967295;");

    QVector<float> dataAcquired = dspVarGroup->getData();
    QCOMPARE(dataAcquired.count(), 1);
    quint32 valueU = *reinterpret_cast<quint32*>(&dataAcquired[0]);
    QCOMPARE(valueU, 4294967295);
    qint32 valueS = *reinterpret_cast<qint32*>(&dataAcquired[0]);
    QCOMPARE(valueS, -1);
}

void test_regression_dsp_var::createInternalVariableNotAvailable()
{
    DspVarGroupClientInterface* dspVarGroup = m_dspIFace->createVariableGroup("createInternalVariableNotAvailable");
    dspVarGroup->addDspVar("Internal1", 1, dspDataTypeFloat, dspInternalSegment);
    dspVarGroup->addDspVar("Internal2", 3, dspDataTypeInt, dspInternalSegment);

    QSignalSpy spy(m_dspIFace.get(), &AbstractServerInterface::serverAnswer);
    m_dspIFace->varList2Dsp();
    TimeMachineObject::feedEventLoop();

    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy[0][2], ZSCPI::scpiAnswer[ZSCPI::errexec]);

    QSignalSpy spyRead(m_dspIFace.get(), &AbstractServerInterface::serverAnswer);
    m_dspIFace->dspMemoryRead(dspVarGroup);
    TimeMachineObject::feedEventLoop();
    QCOMPARE(spyRead.count(), 1);
    QCOMPARE(spyRead[0][2], ZSCPI::scpiAnswer[ZSCPI::errexec]);
}

void test_regression_dsp_var::createInternalVariableWrongSize()
{
    DspVarGroupClientInterface* dspVarGroup = m_dspIFace->createVariableGroup("createInternalVariableWrongSize");
    dspVarGroup->addDspVar("SUBDC", 2, dspDataTypeInt, dspInternalSegment);

    QSignalSpy spy(m_dspIFace.get(), &AbstractServerInterface::serverAnswer);
    m_dspIFace->varList2Dsp();
    TimeMachineObject::feedEventLoop();

    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy[0][2], ZSCPI::scpiAnswer[ZSCPI::errexec]);
}

void test_regression_dsp_var::createInternalVariableWrongType()
{
    DspVarGroupClientInterface* dspVarGroup = m_dspIFace->createVariableGroup("createInternalVariableWrongType");
    dspVarGroup->addDspVar("SUBDC", 1, dspDataTypeFloat, dspInternalSegment);

    QSignalSpy spy(m_dspIFace.get(), &AbstractServerInterface::serverAnswer);
    m_dspIFace->varList2Dsp();
    TimeMachineObject::feedEventLoop();

    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy[0][2], ZSCPI::scpiAnswer[ZSCPI::errexec]);
}

void test_regression_dsp_var::createInternalVariableOk()
{
    DspVarGroupClientInterface* dspVarGroup = m_dspIFace->createVariableGroup("createInternalVariableOk");
    dspVarGroup->addDspVar("SUBDC", 1, dspDataTypeInt, dspInternalSegment);

    QSignalSpy spy(m_dspIFace.get(), &AbstractServerInterface::serverAnswer);
    m_dspIFace->varList2Dsp();
    TimeMachineObject::feedEventLoop();

    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy[0][2], ZSCPI::scpiAnswer[ZSCPI::ack]);

    QSignalSpy spyRead(m_dspIFace.get(), &AbstractServerInterface::serverAnswer);
    m_dspIFace->dspMemoryRead(dspVarGroup);
    TimeMachineObject::feedEventLoop();
    QCOMPARE(spyRead.count(), 1);
    QCOMPARE(spyRead[0][1], ZSCPI::ack);
    QVERIFY(spyRead[0][2].toString().contains("SUBDC:"));

    QSignalSpy spyWrite(m_dspIFace.get(), &AbstractServerInterface::serverAnswer);
    dspVarGroup->setVarData("SUBDC:1;");
    m_dspIFace->dspMemoryWrite(dspVarGroup);
    TimeMachineObject::feedEventLoop();
    QCOMPARE(spyWrite.count(), 1);
    QCOMPARE(spyWrite[0][2], ZSCPI::scpiAnswer[ZSCPI::ack]);
}

void test_regression_dsp_var::createInternalVariablesOk()
{
    DspVarGroupClientInterface* dspVarGroup = m_dspIFace->createVariableGroup("createInternalVariableOk");
    dspVarGroup->addDspVar("SUBDC", 1, dspDataTypeInt, dspInternalSegment);
    dspVarGroup->addDspVar("GAINCORRECTION", 32, dspDataTypeFloat, dspInternalSegment);

    QSignalSpy spy(m_dspIFace.get(), &AbstractServerInterface::serverAnswer);
    m_dspIFace->varList2Dsp();
    TimeMachineObject::feedEventLoop();

    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy[0][2], ZSCPI::scpiAnswer[ZSCPI::ack]);

    QSignalSpy spyRead(m_dspIFace.get(), &AbstractServerInterface::serverAnswer);
    m_dspIFace->dspMemoryRead(dspVarGroup);
    TimeMachineObject::feedEventLoop();
    QCOMPARE(spyRead.count(), 1);
    QCOMPARE(spyRead[0][1], ZSCPI::ack);
    QVERIFY(spyRead[0][2].toString().contains("SUBDC:"));
    QVERIFY(spyRead[0][2].toString().contains("GAINCORRECTION:"));

    QSignalSpy spyWrite(m_dspIFace.get(), &AbstractServerInterface::serverAnswer);
    dspVarGroup->setVarData("SUBDC:1;");
    m_dspIFace->dspMemoryWrite(dspVarGroup);
    TimeMachineObject::feedEventLoop();
    QCOMPARE(spyWrite.count(), 1);
    QCOMPARE(spyWrite[0][2], ZSCPI::scpiAnswer[ZSCPI::ack]);
}

void test_regression_dsp_var::createInternalVariablesSecondNotOk()
{
    DspVarGroupClientInterface* dspVarGroup = m_dspIFace->createVariableGroup("createInternalVariableOk");
    dspVarGroup->addDspVar("SUBDC", 1, dspDataTypeInt, dspInternalSegment);
    dspVarGroup->addDspVar("GAINCORRECTION", 42, dspDataTypeFloat, dspInternalSegment);

    QSignalSpy spy(m_dspIFace.get(), &AbstractServerInterface::serverAnswer);
    m_dspIFace->varList2Dsp();
    TimeMachineObject::feedEventLoop();

    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy[0][2], ZSCPI::scpiAnswer[ZSCPI::errexec]);
}

void test_regression_dsp_var::createAlignedVariableOk()
{
    DspVarGroupClientInterface* dspVarGroup = m_dspIFace->createVariableGroup("createAlignedVariableOk");
    dspVarGroup->addDspVar("TempAligned1", 1, dspDataTypeInt, moduleAlignedMemorySegment);
    dspVarGroup->addDspVar("TempAligned2", 1, dspDataTypeFloat, moduleAlignedMemorySegment);

    QSignalSpy spyCreate(m_dspIFace.get(), &AbstractServerInterface::serverAnswer);
    m_dspIFace->varList2Dsp();
    TimeMachineObject::feedEventLoop();

    QCOMPARE(spyCreate.count(), 1);
    QCOMPARE(spyCreate[0][2], ZSCPI::scpiAnswer[ZSCPI::ack]);

    QSignalSpy spyRead(m_dspIFace.get(), &AbstractServerInterface::serverAnswer);
    m_dspIFace->dspMemoryRead(dspVarGroup);
    TimeMachineObject::feedEventLoop();
    QCOMPARE(spyRead.count(), 1);
    QCOMPARE(spyRead[0][1], ZSCPI::ack);
    QVERIFY(spyRead[0][2].toString().contains("TEMPALIGNED1:"));
    QVERIFY(spyRead[0][2].toString().contains("TEMPALIGNED2:"));
}

void test_regression_dsp_var::createAlignedVariablesMultipleClients()
{
    // create vars/dummy prog client1
    m_dspIFace->setEntityId(1);
    DspVarGroupClientInterface* dspVarGroup1 = m_dspIFace->createVariableGroup("createAlignedVariablesMultipleClients");
    dspVarGroup1->addDspVar("CLIENT1_ALIGNED_VAR1", 1, dspDataTypeFloat, moduleAlignedMemorySegment);
    dspVarGroup1->addDspVar("CLIENT1_ALIGNED_VAR2", 2, dspDataTypeFloat, moduleAlignedMemorySegment);
    m_dspIFace->varList2Dsp();
    m_dspIFace->activateInterface();
    TimeMachineObject::feedEventLoop();

    // connect client2
    Zera::ProxyClientPtr proxyClient2 = Zera::Proxy::getInstance()->getConnectionSmart("127.0.0.1", dspServerPort, m_tcpNetworkFactory);
    std::unique_ptr<Zera::cDSPInterface> dspIFace2 = std::make_unique<Zera::cDSPInterface>();
    dspIFace2->setClientSmart(proxyClient2);
    Zera::Proxy::getInstance()->startConnectionSmart(proxyClient2);
    TimeMachineObject::feedEventLoop();

    // create vars/dummy client2
    dspIFace2->setEntityId(2);
    DspVarGroupClientInterface* dspVarGroup2 = dspIFace2->createVariableGroup("createAlignedVariablesMultipleClients");
    dspVarGroup2->addDspVar("CLIENT2_ALIGNED_VAR1", 3, dspDataTypeFloat, moduleAlignedMemorySegment);
    dspVarGroup2->addDspVar("CLIENT2_ALIGNED_VAR1", 4, dspDataTypeFloat, moduleAlignedMemorySegment);
    dspIFace2->varList2Dsp();
    dspIFace2->activateInterface();
    TimeMachineObject::feedEventLoop();

    ZDspServer* server = m_dspService->getServer();
    QCOMPARE(server->getVarMemOccupied(moduleAlignedMemorySegment), 1+2+3+4);

    QString dumped = TestLogHelpers::dump(ZDspDumpFunctions::getFullDump(server));
    QVERIFY(TestLogHelpers::compareAndLogOnDiffJsonSrc("dump-dsp-memory-dual-client-aligned-mem.json", dumped, TEST_SRC_DIR));
}

void test_regression_dsp_var::createGlobalVariablesMultipleClients()
{
    ZDspServer* server = m_dspService->getServer();
    // create vars/dummy prog client1
    m_dspIFace->setEntityId(1);
    DspVarGroupClientInterface* dspVarGroup1 = m_dspIFace->createVariableGroup("createGlobalVariablesMultipleClients");
    dspVarGroup1->addDspVar("CLIENT1_GLOBAL_VAR1", 1, dspDataTypeFloat, moduleGlobalSegment);
    dspVarGroup1->addDspVar("GLOBAL_VAR_COMMON", 2, dspDataTypeFloat, moduleGlobalSegment);
    m_dspIFace->varList2Dsp();
    m_dspIFace->activateInterface();
    TimeMachineObject::feedEventLoop();

    // connect client2
    Zera::ProxyClientPtr proxyClient2 = Zera::Proxy::getInstance()->getConnectionSmart("127.0.0.1", dspServerPort, m_tcpNetworkFactory);
    std::unique_ptr<Zera::cDSPInterface> dspIFace2 = std::make_unique<Zera::cDSPInterface>();
    dspIFace2->setClientSmart(proxyClient2);
    Zera::Proxy::getInstance()->startConnectionSmart(proxyClient2);
    TimeMachineObject::feedEventLoop();

    // create vars/dummy client2
    dspIFace2->setEntityId(2);
    DspVarGroupClientInterface* dspVarGroup2 = dspIFace2->createVariableGroup("createGlobalVariablesMultipleClients");
    dspVarGroup2->addDspVar("CLIENT2_GLOBAL_VAR2", 1, dspDataTypeFloat, moduleGlobalSegment);
    dspVarGroup2->addDspVar("GLOBAL_VAR_COMMON", 2, dspDataTypeFloat, moduleGlobalSegment);
    dspIFace2->varList2Dsp();
    dspIFace2->activateInterface();
    TimeMachineObject::feedEventLoop();

    QString dumped = TestLogHelpers::dump(ZDspDumpFunctions::getFullDump(server));
    QVERIFY(TestLogHelpers::compareAndLogOnDiffJsonSrc("dump-dsp-memory-dual-client-global-mem.json", dumped, TEST_SRC_DIR));

    constexpr int globalMemSize = 1+1+2;
    QCOMPARE(server->getVarMemOccupied(moduleGlobalSegment), globalMemSize);
    QCOMPARE(ZdspClient::getGlobalMemSizeTotal(), globalMemSize);
}

void test_regression_dsp_var::createGlobalVariablesMultipleClientsVarSizesDifferent()
{
    ZDspServer* server = m_dspService->getServer();

    // create vars/dummy prog client1
    m_dspIFace->setEntityId(1);
    DspVarGroupClientInterface* dspVarGroup1 = m_dspIFace->createVariableGroup("foo");
    dspVarGroup1->addDspVar("GLOBAL_VAR_COMMON", 2, dspDataTypeFloat, moduleGlobalSegment);
    m_dspIFace->varList2Dsp();
    m_dspIFace->activateInterface();
    TimeMachineObject::feedEventLoop();

    // connect client2
    Zera::ProxyClientPtr proxyClient2 = Zera::Proxy::getInstance()->getConnectionSmart("127.0.0.1", dspServerPort, m_tcpNetworkFactory);
    std::unique_ptr<Zera::cDSPInterface> dspIFace2 = std::make_unique<Zera::cDSPInterface>();
    dspIFace2->setClientSmart(proxyClient2);
    Zera::Proxy::getInstance()->startConnectionSmart(proxyClient2);
    TimeMachineObject::feedEventLoop();

    // create vars/dummy client2
    dspIFace2->setEntityId(2);
    DspVarGroupClientInterface* dspVarGroup2 = dspIFace2->createVariableGroup("foo");
    dspVarGroup2->addDspVar("GLOBAL_VAR_COMMON", 1, dspDataTypeFloat, moduleGlobalSegment);
    dspIFace2->varList2Dsp();
    dspIFace2->activateInterface();
    TimeMachineObject::feedEventLoop();

    QString dumped = TestLogHelpers::dump(ZDspDumpFunctions::getFullDump(server));
    QVERIFY(TestLogHelpers::compareAndLogOnDiffJsonSrc("dump-dsp-memory-dual-client-global-mem-different-size.json", dumped, TEST_SRC_DIR));
}

void test_regression_dsp_var::createAllUserTypeVariablesMultipleClients()
{
    ZDspServer* server = m_dspService->getServer();

    // create vars/dummy prog client1
    m_dspIFace->setEntityId(1);
    DspVarGroupClientInterface* dspVarGroup1 = m_dspIFace->createVariableGroup("createGlobalVariablesMultipleClients");
    dspVarGroup1->addDspVar("GLOBAL_VAR_COMMON", 1, dspDataTypeFloat, moduleGlobalSegment);
    dspVarGroup1->addDspVar("CLIENT1_GLOBAL_VAR1", 1, dspDataTypeFloat, moduleGlobalSegment);
    dspVarGroup1->addDspVar("CLIENT1_ALIGNED_VAR1", 1, dspDataTypeFloat, moduleAlignedMemorySegment);
    dspVarGroup1->addDspVar("CLIENT1_ALIGNED_VAR2", 1, dspDataTypeFloat, moduleAlignedMemorySegment);
    dspVarGroup1->addDspVar("CLIENT1_LOCAL_VAR1", 1, dspDataTypeFloat, moduleLocalSegment);
    dspVarGroup1->addDspVar("CLIENT1_LOCAL_VAR2", 1, dspDataTypeFloat, moduleLocalSegment);
    m_dspIFace->varList2Dsp();
    m_dspIFace->activateInterface();
    TimeMachineObject::feedEventLoop();

    // connect client2
    Zera::ProxyClientPtr proxyClient2 = Zera::Proxy::getInstance()->getConnectionSmart("127.0.0.1", dspServerPort, m_tcpNetworkFactory);
    std::unique_ptr<Zera::cDSPInterface> dspIFace2 = std::make_unique<Zera::cDSPInterface>();
    dspIFace2->setClientSmart(proxyClient2);
    Zera::Proxy::getInstance()->startConnectionSmart(proxyClient2);
    TimeMachineObject::feedEventLoop();

    // create vars/dummy client2
    dspIFace2->setEntityId(2);
    DspVarGroupClientInterface* dspVarGroup2 = dspIFace2->createVariableGroup("createGlobalVariablesMultipleClients");
    dspVarGroup2->addDspVar("GLOBAL_VAR_COMMON", 1, dspDataTypeFloat, moduleGlobalSegment);
    dspVarGroup2->addDspVar("CLIENT2_GLOBAL_VAR1", 1, dspDataTypeFloat, moduleGlobalSegment);
    dspVarGroup2->addDspVar("CLIENT2_ALIGNED_VAR1", 1, dspDataTypeFloat, moduleAlignedMemorySegment);
    dspVarGroup2->addDspVar("CLIENT2_LOCAL_VAR1", 1, dspDataTypeFloat, moduleLocalSegment);
    dspVarGroup2->addDspVar("CLIENT2_LOCAL_VAR2", 1, dspDataTypeFloat, moduleLocalSegment);
    dspIFace2->varList2Dsp();
    dspIFace2->activateInterface();
    TimeMachineObject::feedEventLoop();

    QString dumped = TestLogHelpers::dump(ZDspDumpFunctions::getFullDump(server));
    QVERIFY(TestLogHelpers::compareAndLogOnDiffJsonSrc("dump-dsp-memory-all-types-multiple-clients.json", dumped, TEST_SRC_DIR));

    constexpr int localMemSize = 2+2; // 2 per client
    QCOMPARE(server->getVarMemOccupied(moduleLocalSegment), localMemSize);

    constexpr int alignedMemSize = 2+1;
    QCOMPARE(server->getVarMemOccupied(moduleAlignedMemorySegment), alignedMemSize);

    constexpr int globalMemSize = 1+1+1; // one common / one per client (2 clients)
    QCOMPARE(server->getVarMemOccupied(moduleGlobalSegment), globalMemSize);
    QCOMPARE(ZdspClient::getGlobalMemSizeTotal(), globalMemSize);
}

void test_regression_dsp_var::readVariablesAndListenDeviceNode()
{
    DspVarGroupClientInterface* dspVarGroup = m_dspIFace->createVariableGroup("readVariablesAndListenDeviceNode");
    dspVarGroup->addDspVar("ONE_FLOAT", 1, dspDataTypeFloat, moduleLocalSegment);
    dspVarGroup->addDspVar("TWO_FLOAT", 2, dspDataTypeFloat, moduleLocalSegment);
    dspVarGroup->addDspVar("THREE_INT", 3, dspDataTypeInt, moduleLocalSegment);

    m_dspIFace->varList2Dsp();
    TimeMachineObject::feedEventLoop();
    m_dspIFace->activateInterface();
    TimeMachineObject::feedEventLoop();

    TestDeviceNodeDspPtr deviceNode = TestSingletonDeviceNodeDsp::getInstancePtrTest();
    QSignalSpy spyRead(deviceNode.get(), &TestDeviceNodeDsp::sigIoOperation);
    m_dspIFace->dspMemoryRead(dspVarGroup);
    TimeMachineObject::feedEventLoop();

    QCOMPARE(spyRead.count(), 3*2);

    QCOMPARE(spyRead[0][0], "lseek");
    QCOMPARE(spyRead[0][1].toInt(), startAddress);
    QCOMPARE(spyRead[1][0], "read");
    QCOMPARE(spyRead[1][1], "buf");
    QCOMPARE(spyRead[1][2], 1*varSize);

    QCOMPARE(spyRead[2][0], "lseek");
    QCOMPARE(spyRead[2][1], startAddress+1);
    QCOMPARE(spyRead[3][0], "read");
    QCOMPARE(spyRead[3][1], "buf");
    QCOMPARE(spyRead[3][2], 2*varSize);

    QCOMPARE(spyRead[4][0], "lseek");
    QCOMPARE(spyRead[4][1], startAddress+1+2);
    QCOMPARE(spyRead[5][0], "read");
    QCOMPARE(spyRead[5][1], "buf");
    QCOMPARE(spyRead[5][2], 3*varSize);
}

void test_regression_dsp_var::writeFloatVariablesAndListenDeviceNode()
{
    DspVarGroupClientInterface* dspVarGroup = m_dspIFace->createVariableGroup("readVariablesAndListenDeviceNode");
    dspVarGroup->addDspVar("ONE_FLOAT", 1, dspDataTypeFloat, moduleLocalSegment);
    dspVarGroup->addDspVar("TWO_FLOAT", 2, dspDataTypeFloat, moduleLocalSegment);

    m_dspIFace->varList2Dsp();
    TimeMachineObject::feedEventLoop();
    m_dspIFace->activateInterface();
    TimeMachineObject::feedEventLoop();

    dspVarGroup->setVarData("ONE_FLOAT:42.1;");
    dspVarGroup->setVarData("TWO_FLOAT:37.2,38.3;");

    TestDeviceNodeDspPtr deviceNode = TestSingletonDeviceNodeDsp::getInstancePtrTest();
    QSignalSpy spyWrite(deviceNode.get(), &TestDeviceNodeDsp::sigIoOperation);
    m_dspIFace->dspMemoryWrite(dspVarGroup);
    TimeMachineObject::feedEventLoop();

    QCOMPARE(spyWrite.count(), 2);

    QCOMPARE(spyWrite[0][0], "write");
    QCOMPARE(spyWrite[0][1].toInt(), startAddress);
    QByteArray data1 = spyWrite[0][2].toByteArray();
    QCOMPARE(data1, floatToBuff(42.1));
    QCOMPARE(spyWrite[0][3], 1*varSize);

    QCOMPARE(spyWrite[1][0], "write");
    QCOMPARE(spyWrite[1][1], startAddress+1);
    QByteArray data2 = spyWrite[1][2].toByteArray();
    QCOMPARE(data2, floatToBuff(37.2) + floatToBuff(38.3));
    QCOMPARE(spyWrite[1][3], 2*varSize);
}

void test_regression_dsp_var::writeIntVariablesAndListenDeviceNode()
{
    DspVarGroupClientInterface* dspVarGroup = m_dspIFace->createVariableGroup("readVariablesAndListenDeviceNode");
    dspVarGroup->addDspVar("ONE_INT", 1, dspDataTypeInt, moduleLocalSegment);
    dspVarGroup->addDspVar("TWO_INT", 2, dspDataTypeInt, moduleLocalSegment);

    m_dspIFace->varList2Dsp();
    TimeMachineObject::feedEventLoop();
    m_dspIFace->activateInterface();
    TimeMachineObject::feedEventLoop();

    dspVarGroup->setVarData("ONE_INT:666;");
    dspVarGroup->setVarData("TWO_INT:37,999;");

    TestDeviceNodeDspPtr deviceNode = TestSingletonDeviceNodeDsp::getInstancePtrTest();
    QSignalSpy spyWrite(deviceNode.get(), &TestDeviceNodeDsp::sigIoOperation);
    m_dspIFace->dspMemoryWrite(dspVarGroup);
    TimeMachineObject::feedEventLoop();

    QCOMPARE(spyWrite.count(), 2);

    QCOMPARE(spyWrite[0][0], "write");
    QCOMPARE(spyWrite[0][1], startAddress);
    QByteArray data1 = spyWrite[0][2].toByteArray();
    QCOMPARE(data1, intToBuff(666));
    QCOMPARE(spyWrite[0][3], varSize);

    QCOMPARE(spyWrite[1][0], "write");
    QCOMPARE(spyWrite[1][1], startAddress+1);
    QByteArray data2 = spyWrite[1][2].toByteArray();
    QCOMPARE(data2, intToBuff(37) + intToBuff(999));
    QCOMPARE(spyWrite[1][3], 2*varSize);
}

void test_regression_dsp_var::writeMixVariablesAndListenDeviceNode()
{
    DspVarGroupClientInterface* dspVarGroup = m_dspIFace->createVariableGroup("readVariablesAndListenDeviceNode");
    dspVarGroup->addDspVar("ONE_FLOAT", 1, dspDataTypeFloat, moduleLocalSegment);
    dspVarGroup->addDspVar("ONE_INT", 1, dspDataTypeInt, moduleLocalSegment);
    dspVarGroup->addDspVar("TWO_FLOAT", 2, dspDataTypeFloat, moduleLocalSegment);
    dspVarGroup->addDspVar("TWO_INT", 2, dspDataTypeInt, moduleLocalSegment);

    m_dspIFace->varList2Dsp();
    TimeMachineObject::feedEventLoop();
    m_dspIFace->activateInterface();
    TimeMachineObject::feedEventLoop();

    dspVarGroup->setVarData("ONE_FLOAT:42.1;");
    dspVarGroup->setVarData("ONE_INT:666;");
    dspVarGroup->setVarData("TWO_FLOAT:37.2,38.3;");
    dspVarGroup->setVarData("TWO_INT:37,999;");

    TestDeviceNodeDspPtr deviceNode = TestSingletonDeviceNodeDsp::getInstancePtrTest();
    QSignalSpy spyWrite(deviceNode.get(), &TestDeviceNodeDsp::sigIoOperation);
    m_dspIFace->dspMemoryWrite(dspVarGroup);
    TimeMachineObject::feedEventLoop();

    QCOMPARE(spyWrite.count(), 4);

    QCOMPARE(spyWrite[0][0], "write");
    QCOMPARE(spyWrite[0][1].toInt(), startAddress);
    QByteArray data1 = spyWrite[0][2].toByteArray();
    QCOMPARE(data1, floatToBuff(42.1));
    QCOMPARE(spyWrite[0][3], 1*varSize);

    QCOMPARE(spyWrite[1][0], "write");
    QCOMPARE(spyWrite[1][1], startAddress+1);
    QByteArray data2 = spyWrite[1][2].toByteArray();
    QCOMPARE(data2, intToBuff(666));
    QCOMPARE(spyWrite[1][3], varSize);

    QCOMPARE(spyWrite[2][0], "write");
    QCOMPARE(spyWrite[2][1], startAddress+1+1);
    QByteArray data3 = spyWrite[2][2].toByteArray();
    QCOMPARE(data3, floatToBuff(37.2) + floatToBuff(38.3));
    QCOMPARE(spyWrite[2][3], 2*varSize);

    QCOMPARE(spyWrite[3][0], "write");
    QCOMPARE(spyWrite[3][1], startAddress+1+1+2);
    QByteArray data4 = spyWrite[3][2].toByteArray();
    QCOMPARE(data4, intToBuff(37) + intToBuff(999));
    QCOMPARE(spyWrite[3][3], 2*varSize);
}

void test_regression_dsp_var::multipleClientsCreateReadVars()
{
    // create vars client1
    DspVarGroupClientInterface* dspVarGroup1 = m_dspIFace->createVariableGroup("foo");
    dspVarGroup1->addDspVar("CLIENT1_VAR1", 1, dspDataTypeFloat, moduleLocalSegment);
    dspVarGroup1->addDspVar("CLIENT1_VAR2", 2, dspDataTypeFloat, moduleLocalSegment);
    m_dspIFace->varList2Dsp();
    TimeMachineObject::feedEventLoop();

    // connect client2
    Zera::ProxyClientPtr proxyClient2 = Zera::Proxy::getInstance()->getConnectionSmart("127.0.0.1", dspServerPort, m_tcpNetworkFactory);
    std::unique_ptr<Zera::cDSPInterface> dspIFace2 = std::make_unique<Zera::cDSPInterface>();
    dspIFace2->setClientSmart(proxyClient2);
    Zera::Proxy::getInstance()->startConnectionSmart(proxyClient2);
    TimeMachineObject::feedEventLoop();

    // create vars client2
    DspVarGroupClientInterface* dspVarGroup2 = dspIFace2->createVariableGroup("bar");
    dspVarGroup2->addDspVar("CLIENT2_VAR1", 3, dspDataTypeFloat, moduleLocalSegment);
    dspVarGroup2->addDspVar("CLIENT2_VAR2", 4, dspDataTypeFloat, moduleLocalSegment);
    dspIFace2->varList2Dsp();
    TimeMachineObject::feedEventLoop();

    // client1 read client1 vars
    QSignalSpy spyRead1(m_dspIFace.get(), &AbstractServerInterface::serverAnswer);
    m_dspIFace->dspMemoryRead(dspVarGroup1);
    TimeMachineObject::feedEventLoop();
    QCOMPARE(spyRead1[0][1], ZSCPI::ack);
    QCOMPARE(spyRead1[0][2].toString(), "CLIENT1_VAR1:0;CLIENT1_VAR2:0,0;");
    spyRead1.clear();
    // client1 read client2 vars
    m_dspIFace->dspMemoryRead(dspVarGroup2);
    TimeMachineObject::feedEventLoop();
    QCOMPARE(spyRead1[0][2].toString(), "errexec");

    // client2 read client2 vars
    QSignalSpy spyRead2(dspIFace2.get(), &AbstractServerInterface::serverAnswer);
    dspIFace2->dspMemoryRead(dspVarGroup2);
    TimeMachineObject::feedEventLoop();
    QCOMPARE(spyRead2[0][1], ZSCPI::ack);
    QCOMPARE(spyRead2[0][2].toString(), "CLIENT2_VAR1:0,0,0;CLIENT2_VAR2:0,0,0,0;");
    spyRead2.clear();
    // client2 read client1 vars
    dspIFace2->dspMemoryRead(dspVarGroup1);
    TimeMachineObject::feedEventLoop();
    QCOMPARE(spyRead2[0][2].toString(), "errexec");
}

extern DspMemorySectionInternal dm32DspWorkspace;

void test_regression_dsp_var::serverReadDspWorkspaceVariableAndListenDeviceNode()
{
    ZdspClient* testServerlient = m_dspService->createTestClient();
    TestDeviceNodeDspPtr deviceNode = TestSingletonDeviceNodeDsp::getInstancePtrTest();
    QSignalSpy spyRead(deviceNode.get(), &TestDeviceNodeDsp::sigIoOperation);

    DspVarDeviceNodeInOut dspInOut(m_zdspSupportFactory);
    dspInOut.readDspVarList("FREQENCY,1;", &testServerlient->m_dspVarResolver);

    QCOMPARE(spyRead.count(), 2);
    QCOMPARE(spyRead[0][0], "lseek");
    QCOMPARE(spyRead[0][1].toInt(), dm32DspWorkspace.m_startAddress);
    QCOMPARE(spyRead[1][0], "read");
    QCOMPARE(spyRead[1][1], "buf");
    QCOMPARE(spyRead[1][2], 1*varSize);
}

extern DspMemorySectionInternal dm32DialogWorkSpace;

void test_regression_dsp_var::serverWriteDspDialogWorkspaceVariableAndListenDeviceNode()
{
    ZdspClient* testServerlient = m_dspService->createTestClient();
    TestDeviceNodeDspPtr deviceNode = TestSingletonDeviceNodeDsp::getInstancePtrTest();
    QSignalSpy spyWrite(deviceNode.get(), &TestDeviceNodeDsp::sigIoOperation);

    // Note: A real world DSP write is more complex - see ZDspServer::sendCommand2Dsp
    DspVarDeviceNodeInOut dspInOut(m_zdspSupportFactory);
    dspInOut.writeDspVars("DSPCMDPAR,2,42;", &testServerlient->m_dspVarResolver);

    QCOMPARE(spyWrite.count(), 1);
    QCOMPARE(spyWrite[0][0], "write");
    QCOMPARE(spyWrite[0][1].toInt(), dm32DialogWorkSpace.m_startAddress);
    QCOMPARE(spyWrite[0][2], intToBuff(2) + intToBuff(42));
    QCOMPARE(spyWrite[0][3], 2*varSize);
}

extern DspMemorySectionInternal dm32UserWorkSpace;

void test_regression_dsp_var::serverReadDspUserWorkspaceVariableAndListenDeviceNode()
{
    ZdspClient* testServerlient = m_dspService->createTestClient();
    TestDeviceNodeDspPtr deviceNode = TestSingletonDeviceNodeDsp::getInstancePtrTest();
    QSignalSpy spyRead(deviceNode.get(), &TestDeviceNodeDsp::sigIoOperation);

    DspVarDeviceNodeInOut dspInOut(m_zdspSupportFactory);
    dspInOut.readDspVarList("UWSPACE,1;", &testServerlient->m_dspVarResolver);

    QCOMPARE(spyRead.count(), 2);
    QCOMPARE(spyRead[0][0], "lseek");
    QCOMPARE(spyRead[0][1].toInt(), dm32UserWorkSpace.m_startAddress);
    QCOMPARE(spyRead[1][0], "read");
    QCOMPARE(spyRead[1][1], "buf");
    QCOMPARE(spyRead[1][2], 1*varSize);
}

extern DspMemorySectionInternal dm32CmdList;

void test_regression_dsp_var::serverReadDspCmdListVariableAndListenDeviceNode()
{
    ZdspClient* testServerlient = m_dspService->createTestClient();
    TestDeviceNodeDspPtr deviceNode = TestSingletonDeviceNodeDsp::getInstancePtrTest();
    QSignalSpy spyRead(deviceNode.get(), &TestDeviceNodeDsp::sigIoOperation);

    DspVarDeviceNodeInOut dspInOut(m_zdspSupportFactory);
    dspInOut.readDspVarList("CMDLIST,1;", &testServerlient->m_dspVarResolver);

    QCOMPARE(spyRead.count(), 2);
    QCOMPARE(spyRead[0][0], "lseek");
    // Yes detailed implementation background but we need to test not only the first in mem section
    // CMDLIST is second variable in dm32CmdList
    QCOMPARE(spyRead[0][1].toInt(), dm32CmdList.m_startAddress + dm32CmdList.getDspVar(0)->size);
    QCOMPARE(spyRead[1][0], "read");
    QCOMPARE(spyRead[1][1], "buf");
    QCOMPARE(spyRead[1][2], 1*varSize);
}

extern DspMemorySectionInternal symbConsts1;

void test_regression_dsp_var::serverReadDspChannelDataVariableAndListenDeviceNode()
{
    ZdspClient* testServerlient = m_dspService->createTestClient();
    TestDeviceNodeDspPtr deviceNode = TestSingletonDeviceNodeDsp::getInstancePtrTest();
    QSignalSpy spyRead(deviceNode.get(), &TestDeviceNodeDsp::sigIoOperation);

    DspVarDeviceNodeInOut dspInOut(m_zdspSupportFactory);
    dspInOut.readDspVarList("CH0,32;", &testServerlient->m_dspVarResolver);

    QCOMPARE(spyRead.count(), 2);
    QCOMPARE(spyRead[0][0], "lseek");
    QCOMPARE(spyRead[0][1].toInt(), symbConsts1.m_startAddress);
    QCOMPARE(spyRead[1][0], "read");
    QCOMPARE(spyRead[1][1], "buf");
    QCOMPARE(spyRead[1][2], 32*varSize);
}

void test_regression_dsp_var::dspVarMemSizeInitialHack()
{
    DspVarGroupClientInterface* dspVarGroup = m_dspIFace->createVariableGroup("dspVarMemSizeInitialHack");
    dspVarGroup->addDspVar("ONE_FLOAT", 1, dspDataTypeFloat, moduleLocalSegment);
    dspVarGroup->addDspVar("ONE_INT", 1, dspDataTypeInt, moduleLocalSegment);
    dspVarGroup->addDspVar("TWO_FLOAT", 2, dspDataTypeFloat, moduleLocalSegment);
    dspVarGroup->addDspVar("TWO_INT", 2, dspDataTypeInt, moduleLocalSegment);
    constexpr int resultSize = 1+1+2+2;

    dspVarGroup->addDspVar("Temp1", 1, dspDataTypeFloat, moduleLocalSegment);
    dspVarGroup->addDspVar("Temp2", 3, dspDataTypeInt, moduleLocalSegment);
    constexpr int tempSize = 1+3;

    // Internal vars are created by DSP and do not make it in server size.
    // Clients add them just to allow access by their addresses.
    dspVarGroup->addDspVar("SUBDC", 1, dspDataTypeInt, dspInternalSegment);
    dspVarGroup->addDspVar("GAINCORRECTION", 32, dspDataTypeFloat, dspInternalSegment);

    dspVarGroup->addDspVar("Param1", 2, dspDataTypeFloat, moduleLocalSegment);
    dspVarGroup->addDspVar("Param2", 4, dspDataTypeInt, moduleLocalSegment);
    constexpr int paramSize = 2+4;

    // Access client calculation directly for now
    const QString varString = m_dspIFace->varList2String();
    ZdspClient* testServerlient = m_dspService->createTestClient();
    testServerlient->setVarList(varString);

    int serverMemSize = testServerlient->getMemSize(moduleLocalSegment);
    int clientMemSize = dspVarGroup->getUserMemSize();
    QCOMPARE(serverMemSize, clientMemSize);
    QCOMPARE(serverMemSize, resultSize + tempSize + paramSize);
}

void test_regression_dsp_var::dspInternalVariables21262()
{
    m_dspService.reset();
    m_zdspSupportFactory.reset();
    TimeMachineObject::feedEventLoop();

    m_zdspSupportFactory = std::make_shared<TestFactoryZdspSupport>(DeviceNodeDsp::MAGIC_ID21262);
    m_dspService = std::make_unique<TestZdsp1dForVarAccess>(m_zdspSupportFactory, m_tcpNetworkFactory, ":/adsp-21262.xml");
    TimeMachineObject::feedEventLoop();

    QString dumped = TestLogHelpers::dump(ZDspDumpFunctions::getStaticMemAllocation());
    QVERIFY(TestLogHelpers::compareAndLogOnDiffJsonSrc("dump-dsp-internal-vars-21262.json", dumped, TEST_SRC_DIR));
}

void test_regression_dsp_var::dspInternalVariables21362()
{
    QString dumped = TestLogHelpers::dump(ZDspDumpFunctions::getStaticMemAllocation());
    QVERIFY(TestLogHelpers::compareAndLogOnDiffJsonSrc("dump-dsp-internal-vars-21362.json", dumped, TEST_SRC_DIR));
}

QByteArray test_regression_dsp_var::floatToBuff(float value)
{
    QByteArray buffer(4, 0);
    QDataStream bas (&buffer, QIODevice::Unbuffered | QIODevice::ReadWrite);
    bas.setByteOrder(QDataStream::LittleEndian);
    bas.setFloatingPointPrecision(QDataStream::SinglePrecision);
    bas << value;
    return buffer;
}

QByteArray test_regression_dsp_var::intToBuff(qint32 value)
{
    QByteArray buffer(4, 0);
    QDataStream bas (&buffer, QIODevice::Unbuffered | QIODevice::ReadWrite);
    bas.setByteOrder(QDataStream::LittleEndian);
    bas.setFloatingPointPrecision(QDataStream::SinglePrecision);
    bas << value;
    return buffer;
}
