#ifndef SECINITFORTEST_H
#define SECINITFORTEST_H

#include "proxyclientfortest.h"
#include <secinterface.h>
#include <memory>

class SecInitForTest
{
public:
    SecInitForTest();
    std::shared_ptr<Zera::cSECInterface> getSecInterface();
    Zera::ProxyClientForTestPtr getProxyClient();
private:
    std::shared_ptr<Zera::cSECInterface> m_secInterface;
    Zera::ProxyClientForTestPtr m_proxyClient;
};

#endif // SECINITFORTEST_H
