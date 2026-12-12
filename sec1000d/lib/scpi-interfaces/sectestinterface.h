#ifndef SECTESTINTERFACE_H
#define SECTESTINTERFACE_H

#include "secchannel.h"
#include <scpiserverconnection.h>

class SecTestInterface : public ScpiServerConnection
{
    Q_OBJECT
public:
    explicit SecTestInterface(const std::shared_ptr<cSCPI> &scpiInterface, const QList<SecChannel*> &channels);
    void initSCPIConnection() override;

    static constexpr int MaxIterations = 1000;
private:
    void executeProtoScpi(int cmdCode, const ProtonetCommandPtr &protoCmd) override;
    QString scpiRunTest(const cSCPICommand &cmd);
    QString runTest(int iterationCount);

    QList<SecChannel*> m_secChannels;
};

#endif // SECTESTINTERFACE_H
