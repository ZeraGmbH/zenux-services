#include "test_tasksecfpgaregio.h"
#include "tasksecfpgaregio.h"
#include "secinitfortest.h"
#include "scpifullcmdcheckerfortest.h"
#include <timemachinefortest.h>
#include <tasktesthelper.h>
#include <QTest>

QTEST_MAIN(test_tasksecfpgaregio)

static const int iterationCount = 7;
static const char* successResponse = "OK: 1792 transactions";
static const char* errorResponse = "ERROR: 1792 transactions / 3 errors";

void test_tasksecfpgaregio::checkScpiSend()
{
    SecInitForTest sec;
    std::shared_ptr<QString> result = std::make_shared<QString>();
    TaskTemplatePtr task = TaskSecFpgaRegIo::create(sec.getSecInterface(),
                                                    iterationCount,
                                                    result,
                                                    EXPIRE_INFINITE);
    task->start();
    TimeMachineObject::feedEventLoop();
    QStringList scpiSent = sec.getProxyClient()->getReceivedCommands();
    QCOMPARE(scpiSent.count(), 1);
    QCOMPARE(scpiSent[0], QString("TEST:FPGAREGIO %1;").arg(iterationCount));
    ScpiFullCmdCheckerForTest scpiChecker("TEST:FPGAREGIO", SCPI::isCmdwP);
    QVERIFY(scpiChecker.matches(scpiSent[0]));
}

void test_tasksecfpgaregio::returnsResultOnSuccess()
{
    SecInitForTest sec;
    sec.getProxyClient()->setAnswers(ServerTestAnswerList() << ServerTestAnswer(ack, successResponse));
    std::shared_ptr<QString> result = std::make_shared<QString>();
    TaskTemplatePtr task = TaskSecFpgaRegIo::create(sec.getSecInterface(),
                                                    iterationCount,
                                                    result,
                                                    EXPIRE_INFINITE);
    TaskTestHelper helper(task.get());
    task->start();
    TimeMachineObject::feedEventLoop();
    QCOMPARE(helper.okCount(), 1);
    QCOMPARE(helper.errCount(), 0);
    QCOMPARE(*result, QString(successResponse));
}

void test_tasksecfpgaregio::failsOnErrorAnswer()
{
    SecInitForTest sec;
    sec.getProxyClient()->setAnswers(ServerTestAnswerList() << ServerTestAnswer(ack, errorResponse));
    std::shared_ptr<QString> result = std::make_shared<QString>();
    TaskTemplatePtr task = TaskSecFpgaRegIo::create(sec.getSecInterface(),
                                                    iterationCount,
                                                    result,
                                                    EXPIRE_INFINITE);
    TaskTestHelper helper(task.get());
    task->start();
    TimeMachineObject::feedEventLoop();
    QCOMPARE(helper.okCount(), 0);
    QCOMPARE(helper.errCount(), 1);
    QCOMPARE(*result, QString(errorResponse)); // answer is still available for evaluation
}

void test_tasksecfpgaregio::timeoutAndErrFunc()
{
    SecInitForTest sec;
    int localErrorCount = 0;
    std::shared_ptr<QString> result = std::make_shared<QString>();
    TaskTemplatePtr task = TaskSecFpgaRegIo::create(sec.getSecInterface(),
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
