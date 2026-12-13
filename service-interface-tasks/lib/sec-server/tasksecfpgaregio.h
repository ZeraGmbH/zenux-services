#ifndef TASKSECFPGAREGIO_H
#define TASKSECFPGAREGIO_H

#include "taskservertransactiontemplate.h"

// Runs the SEC server side FPGA register IO test via SCPI TEST:FPGAREGIO
// * server answers "OK: <n> transactions" on success
// * server answers "ERROR: <n> transactions / <m> errors" if register check failed
// * the answer is stored in resultReceived - the task succeeds only on "OK" answers
class TaskSecFpgaRegIo : public TaskServerTransactionTemplate
{
    Q_OBJECT
public:
    static TaskTemplatePtr create(const AbstractServerInterfacePtr &secInterface,
                                  int iterationCount,
                                  std::shared_ptr<QString> resultReceived,
                                  int timeout, std::function<void()> additionalErrorHandler = []{});
    TaskSecFpgaRegIo(const AbstractServerInterfacePtr &secInterface,
                     int iterationCount,
                     std::shared_ptr<QString> resultReceived);

private:
    quint32 sendToServer() override;
    bool handleCheckedServerAnswer(const QVariant &answer) override;
    const int m_iterationCount;
    const std::shared_ptr<QString> m_resultReceived;
};

#endif // TASKSECFPGAREGIO_H
