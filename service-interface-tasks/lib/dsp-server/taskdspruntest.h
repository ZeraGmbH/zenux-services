#ifndef TASKDSPRUNTEST_H
#define TASKDSPRUNTEST_H

#include <taskservertransactiontemplate.h>
#include <dspinterface.h>

// Runs the DSP server side test via SCPI SYSTEM:DSP:TEST <test-type> <count>
// * test-type 0: boot test - server answers "Test booting dsp <n> times, errors <m>"
// * test-type 1: data write/read test - server answers
//   "Test write/read dsp data, <n> times <m> bytes transferred, no errors"
// * the answer is stored in resultReceived - the task succeeds only if the
//   server reported no errors
class TaskDspRunTest : public TaskServerTransactionTemplate
{
    Q_OBJECT
public:
    static TaskTemplatePtr create(const Zera::DspInterfacePtr &dspInterface,
                                  int testType,
                                  int iterationCount,
                                  std::shared_ptr<QString> resultReceived,
                                  int timeout, std::function<void()> additionalErrorHandler = []{});
    TaskDspRunTest(const Zera::DspInterfacePtr &dspInterface,
                   int testType,
                   int iterationCount,
                   std::shared_ptr<QString> resultReceived);

private:
    quint32 sendToServer() override;
    bool handleCheckedServerAnswer(const QVariant &answer) override;
    const Zera::DspInterfacePtr m_dspInterface;
    const int m_testType;
    const int m_iterationCount;
    const std::shared_ptr<QString> m_resultReceived;
};

#endif // TASKDSPRUNTEST_H