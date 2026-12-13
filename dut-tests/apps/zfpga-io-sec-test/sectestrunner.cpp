#include "sectestrunner.h"
#include <taskcontainersequence.h>
#include <taskserverconnectionstart.h>
#include <tasksecfpgaregio.h>
#include <tcpnetworkfactory.h>

// CONNECTION_TIMEOUT comes from abstractserverInterface.h
// The server runs the complete register IO test inside one SCPI transaction -
// give it plenty of time, especially for a high iteration count
static constexpr int FPGA_REGIO_TRANSACTION_TIMEOUT = 120000;

SecTestRunner::SecTestRunner(const QString &serverAddress, quint16 serverPort) :
    m_serverAddress(serverAddress),
    m_serverPort(serverPort)
{
}

void SecTestRunner::startTest(int iterations)
{
    m_secInterface->setClientSuperSmart(NetworkConnectionInfo(m_serverAddress, m_serverPort),
                                        VeinTcp::TcpNetworkFactory::create());

    m_taskSequence = TaskContainerSequence::create(TaskContainerSequence::StopOnFirstTaskFail);
    connect(m_taskSequence.get(), &TaskTemplate::sigFinish,
            this, &SecTestRunner::onSequenceFinished);

    m_taskSequence->addSub(TaskServerConnectionStart::create(m_secInterface->getClientSmart(),
                                                             CONNECTION_TIMEOUT));
    m_taskSequence->addSub(TaskSecFpgaRegIo::create(m_secInterface,
                                                    iterations,
                                                    m_resultStr,
                                                    FPGA_REGIO_TRANSACTION_TIMEOUT));
    m_taskSequence->start();
}

void SecTestRunner::onSequenceFinished(bool ok)
{
    emit onTestFinished(ok, *m_resultStr);
}
