#include "taskdspruntest.h"
#include <taskdecoratortimeout.h>

TaskTemplatePtr TaskDspRunTest::create(const Zera::DspInterfacePtr &dspInterface,
                                       int testType,
                                       int iterationCount,
                                       std::shared_ptr<QString> resultReceived,
                                       int timeout, std::function<void ()> additionalErrorHandler)
{
    return TaskDecoratorTimeout::wrapTimeout(timeout,
                                             std::make_unique<TaskDspRunTest>(
                                                 dspInterface,
                                                 testType,
                                                 iterationCount,
                                                 resultReceived),
                                             additionalErrorHandler);
}

TaskDspRunTest::TaskDspRunTest(const Zera::DspInterfacePtr &dspInterface,
                               int testType,
                               int iterationCount,
                               std::shared_ptr<QString> resultReceived) :
    TaskServerTransactionTemplate(dspInterface),
    m_dspInterface(dspInterface),
    m_testType(testType),
    m_iterationCount(iterationCount),
    m_resultReceived(resultReceived)
{
}

quint32 TaskDspRunTest::sendToServer()
{
    // server side expects the format 'SYSTEM:DSP:TEST <test-type [0;1]> <count>;'
    return m_dspInterface->scpiCommand(QString("SYSTEM:DSP:TEST %1 %2;").arg(m_testType).arg(m_iterationCount));
}

bool TaskDspRunTest::handleCheckedServerAnswer(const QVariant &answer)
{
    const QString answerStr = answer.toString();
    *m_resultReceived = answerStr;
    if (m_testType == 0)
        // boot test - the server reports the failed reset/boot cycles inside the answer
        return answerStr.endsWith("errors 0");
    // data test - the server only answers with "no errors" on success
    return answerStr.contains("no errors");
}