#include "dsptestrunner.h"
#include <taskcontainersequence.h>
#include <taskserverconnectionstart.h>
#include <taskdspruntest.h>
#include <tcpnetworkfactory.h>

// The server runs the complete dsp test inside one SCPI transaction - test type
// 0 resets and boots the dsp once per iteration, so give it plenty of time,
// especially for a high iteration count
static constexpr int DSP_TEST_TRANSACTION_TIMEOUT = 300*1000;

DspTestRunner::DspTestRunner(const QString &serverAddress, quint16 serverPort) :
    m_serverAddress(serverAddress),
    m_serverPort(serverPort)
{
}

void DspTestRunner::startTest(int testType, int iterations)
{
    m_dspInterface->setClientSuperSmart(NetworkConnectionInfo(m_serverAddress, m_serverPort),
                                        VeinTcp::TcpNetworkFactory::create());

    m_taskSequence = TaskContainerSequence::create(TaskContainerSequence::StopOnFirstTaskFail);
    connect(m_taskSequence.get(), &TaskTemplate::sigFinish,
            this, &DspTestRunner::onSequenceFinished);

    m_taskSequence->addSub(TaskServerConnectionStart::create(m_dspInterface->getClientSmart(),
                                                             CONNECTION_TIMEOUT));
    m_taskSequence->addSub(TaskDspRunTest::create(m_dspInterface,
                                                  testType,
                                                  iterations,
                                                  m_resultStr,
                                                  DSP_TEST_TRANSACTION_TIMEOUT));
    m_taskSequence->start();
}

void DspTestRunner::onSequenceFinished(bool ok)
{
    emit onTestFinished(ok, *m_resultStr);
}