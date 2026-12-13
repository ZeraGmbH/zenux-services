#include "test_taskdspruntest.h"
#include "taskdspruntest.h"
#include "scpifullcmdcheckerfortest.h"
#include <dspinitfortest.h>
#include <tasktesthelper.h>
#include <timertestdefaults.h>
#include <timemachinefortest.h>
#include <QTest>

QTEST_MAIN(test_taskdspruntest)

static const int bootTestType = 0;
static const int dataTestType = 1;
static const int iterationCount = 7;
static const char* bootSuccessResponse = "Test booting dsp 7 times, errors 0";
static const char* bootErrorResponse = "Test booting dsp 7 times, errors 3";
static const char* dataSuccessResponse = "Test write/read dsp data, 7 times 40000 bytes transferred, no errors";

void test_taskdspruntest::checkScpiSend()
{
    DspInitForTest dsp;
    std::shared_ptr<QString> result = std::make_shared<QString>();
    TaskTemplatePtr task = TaskDspRunTest::create(dsp.getDspInterface(),
                                                  bootTestType,
                                                  iterationCount,
                                                  result,
                                                  EXPIRE_INFINITE);
    task->start();
    TimeMachineObject::feedEventLoop();
    QStringList scpiSent = dsp.getProxyClient()->getReceivedCommands();
    QCOMPARE(scpiSent.count(), 1);
    QCOMPARE(scpiSent[0], QString("SYSTEM:DSP:TEST %1 %2;").arg(bootTestType).arg(iterationCount));
    ScpiFullCmdCheckerForTest scpiChecker("SYSTEM:DSP:TEST", SCPI::isCmdwP);
    QVERIFY(scpiChecker.matches(scpiSent[0]));
}

void test_taskdspruntest::returnsResultOnSuccess()
{
    DspInitForTest dsp;
    dsp.getProxyClient()->setAnswers(ServerTestAnswerList() << ServerTestAnswer(ack, bootSuccessResponse));
    std::shared_ptr<QString> result = std::make_shared<QString>();
    TaskTemplatePtr task = TaskDspRunTest::create(dsp.getDspInterface(),
                                                  bootTestType,
                                                  iterationCount,
                                                  result,
                                                  EXPIRE_INFINITE);
    TaskTestHelper helper(task.get());
    task->start();
    TimeMachineObject::feedEventLoop();
    QCOMPARE(helper.okCount(), 1);
    QCOMPARE(helper.errCount(), 0);
    QCOMPARE(*result, QString(bootSuccessResponse));
}

void test_taskdspruntest::failsOnErrorAnswer()
{
    DspInitForTest dsp;
    dsp.getProxyClient()->setAnswers(ServerTestAnswerList() << ServerTestAnswer(ack, bootErrorResponse));
    std::shared_ptr<QString> result = std::make_shared<QString>();
    TaskTemplatePtr task = TaskDspRunTest::create(dsp.getDspInterface(),
                                                  bootTestType,
                                                  iterationCount,
                                                  result,
                                                  EXPIRE_INFINITE);
    TaskTestHelper helper(task.get());
    task->start();
    TimeMachineObject::feedEventLoop();
    QCOMPARE(helper.okCount(), 0);
    QCOMPARE(helper.errCount(), 1);
    QCOMPARE(*result, QString(bootErrorResponse)); // answer is still available for evaluation
}

void test_taskdspruntest::returnsResultOnSuccessForDataTest()
{
    DspInitForTest dsp;
    dsp.getProxyClient()->setAnswers(ServerTestAnswerList() << ServerTestAnswer(ack, dataSuccessResponse));
    std::shared_ptr<QString> result = std::make_shared<QString>();
    TaskTemplatePtr task = TaskDspRunTest::create(dsp.getDspInterface(),
                                                  dataTestType,
                                                  iterationCount,
                                                  result,
                                                  EXPIRE_INFINITE);
    TaskTestHelper helper(task.get());
    task->start();
    TimeMachineObject::feedEventLoop();
    QCOMPARE(helper.okCount(), 1);
    QCOMPARE(helper.errCount(), 0);
    QCOMPARE(*result, QString(dataSuccessResponse));
}

void test_taskdspruntest::timeoutAndErrFunc()
{
    DspInitForTest dsp;
    int localErrorCount = 0;
    std::shared_ptr<QString> result = std::make_shared<QString>();
    TaskTemplatePtr task = TaskDspRunTest::create(dsp.getDspInterface(),
                                                  bootTestType,
                                                  iterationCount,
                                                  result,
                                                  DEFAULT_EXPIRE,
                                                  [&]{
                                                      localErrorCount++;
                                                  });
    TaskTestHelper helper(task.get());
    task->start();
    TimeMachineForTest::getInstance()->processTimers(DEFAULT_EXPIRE_WAIT);
    QCOMPARE(localErrorCount, 1);
    QCOMPARE(helper.okCount(), 0);
    QCOMPARE(helper.errCount(), 1);
    QCOMPARE(helper.signalDelayMs(), DEFAULT_EXPIRE);
}