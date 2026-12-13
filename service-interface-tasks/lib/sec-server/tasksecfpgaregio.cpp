#include "tasksecfpgaregio.h"
#include <taskdecoratortimeout.h>

TaskTemplatePtr TaskSecFpgaRegIo::create(const AbstractServerInterfacePtr &secInterface,
                                         int iterationCount,
                                         std::shared_ptr<QString> resultReceived,
                                         int timeout, std::function<void ()> additionalErrorHandler)
{
    return TaskDecoratorTimeout::wrapTimeout(timeout,
                                             std::make_unique<TaskSecFpgaRegIo>(
                                                 secInterface,
                                                 iterationCount,
                                                 resultReceived),
                                             additionalErrorHandler);
}

TaskSecFpgaRegIo::TaskSecFpgaRegIo(const AbstractServerInterfacePtr &secInterface,
                                   int iterationCount,
                                   std::shared_ptr<QString> resultReceived) :
    TaskServerTransactionTemplate(secInterface),
    m_iterationCount(iterationCount),
    m_resultReceived(resultReceived)
{
}

quint32 TaskSecFpgaRegIo::sendToServer()
{
    // the ";" is needed - server side checks cmd.isCommand(1) which only counts ";" terminated params
    return m_interface->scpiCommand(QString("TEST:FPGAREGIO %1;").arg(m_iterationCount));
}

bool TaskSecFpgaRegIo::handleCheckedServerAnswer(const QVariant &answer)
{
    const QString answerStr = answer.toString();
    *m_resultReceived = answerStr;
    return answerStr.startsWith("OK");
}
