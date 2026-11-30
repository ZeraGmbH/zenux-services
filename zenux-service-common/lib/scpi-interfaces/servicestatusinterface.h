#ifndef SERVICESTATUSINTERFACE_H
#define SERVICESTATUSINTERFACE_H

#include "scpiserverconnection.h"
#include "abstractadjstatus.h"
#include "abstractfactoryi2cctrl.h"
#include "timertemplateqt.h"
#include <scpi.h>

static constexpr int AUTH_POLLING_PERIOD_MS = 1000;

class ServiceStatusInterface: public ScpiServerConnection
{
    Q_OBJECT
public:
    ServiceStatusInterface(const std::shared_ptr<cSCPI> &scpiInterface,
                           AbstractAdjStatus *adjustmentStatusInterface,
                           const AbstractFactoryI2cCtrlPtr &ctrlFactory,
                           bool hasSourceGenerator);
    void initSCPIConnection() override;
    bool isAuthorisationGranted() const;
signals:
    void sigAuthorisationStatusChanged(bool authorizationGranted);

private:
    void executeProtoScpi(int cmdCode, const ProtonetCommandPtr &protoCmd) override;
    QString getAuthorizationStatus(); // Schnubbel query: "1" allowed / "0" denied
    QString getControllerAvail();

    const AbstractAdjStatus *m_adjustmentStatusInterface;
    AbstractFactoryI2cCtrlPtr m_ctrlFactory;
    NotificationString m_notifierAutorization;
    TimerTemplateQtPtr m_periodicTimer;
    const bool m_hasSourceGenerator;
};

#endif // SERVICESTATUSINTERFACE_H
