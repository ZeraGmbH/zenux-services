#include "secinitfortest.h"
#include <timerfactoryqtfortest.h>
#include <timemachinefortest.h>

SecInitForTest::SecInitForTest() :
    m_secInterface(std::make_shared<Zera::cSECInterface>()),
    m_proxyClient(Zera::ProxyClientForTest::create())
{
    m_secInterface->setClientSmart(m_proxyClient);
    TimeMachineForTest::reset();
    TimerFactoryQtForTest::enableTest();
}

std::shared_ptr<Zera::cSECInterface> SecInitForTest::getSecInterface()
{
    return m_secInterface;
}

Zera::ProxyClientForTestPtr SecInitForTest::getProxyClient()
{
    return m_proxyClient;
}
