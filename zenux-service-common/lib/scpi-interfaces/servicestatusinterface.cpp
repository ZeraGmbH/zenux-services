#include "servicestatusinterface.h"
#include "protonetcommand.h"
#include <timerfactoryqt.h>
#include "zscpi_response_definitions.h"
#include <scpi.h>

enum StatusCommands
{
    cmdDevice,
    cmdAdjustment,
    cmdAuthorization,
};

ServiceStatusInterface::ServiceStatusInterface(const std::shared_ptr<cSCPI> &scpiInterface,
                                               AbstractAdjStatus *adjustmentStatusInterface,
                                               const AbstractFactoryI2cCtrlPtr &ctrlFactory,
                                               bool hasSourceGenerator) :
    ScpiServerConnection(scpiInterface),
    m_adjustmentStatusInterface(adjustmentStatusInterface),
    m_ctrlFactory(ctrlFactory),
    m_periodicTimer(TimerFactoryQt::createPeriodic(AUTH_POLLING_PERIOD_MS)),
    m_hasSourceGenerator(hasSourceGenerator)
{
    connect(m_periodicTimer.get(), &TimerTemplateQt::sigExpired,
            this, &ServiceStatusInterface::getAuthorizationStatus);
}

void ServiceStatusInterface::initSCPIConnection()
{
    addDelegate("STATUS", "DEVICE",SCPI::isQuery, m_scpiInterface, cmdDevice);
    addDelegate("STATUS", "ADJUSTMENT", SCPI::isQuery, m_scpiInterface, cmdAdjustment);
    addDelegate("STATUS", "AUTHORIZATION", SCPI::isQuery, m_scpiInterface, cmdAuthorization, &m_notifierAutorization);
    m_periodicTimer->start();
}

bool ServiceStatusInterface::isAuthorisationGranted() const
{
    return m_notifierAutorization.getString() == "1";
}

void ServiceStatusInterface::executeProtoScpi(int cmdCode, const ProtonetCommandPtr &protoCmd)
{
    cSCPICommand cmd = protoCmd->m_sInput;
    if (cmd.isQuery()) {
        switch (cmdCode)
        {
        case cmdDevice:
            protoCmd->m_sOutput = getControllerAvail();
            break;
        case cmdAdjustment:
            protoCmd->m_sOutput = QString("%1").arg(m_adjustmentStatusInterface->getAdjustmentStatus());
            break;
        case cmdAuthorization:
            protoCmd->m_sOutput = getAuthorizationStatus();
            break;
        }
    }
    else
        protoCmd->m_sOutput = ZSCPI::scpiAnswer[ZSCPI::nak];

    if (protoCmd->m_bwithOutput)
        emit cmdExecutionDone(protoCmd);
}

QString ServiceStatusInterface::getControllerAvail()
{
    bool dummy;
    if (m_ctrlFactory->getPermissionCheckController()->hasPermission(dummy)) // no problem reading from atmel
        return "1"; // means device available
    else
        return "0";
}

QString ServiceStatusInterface::getAuthorizationStatus()
{
    QString status = "0";
    bool enable;
    if (m_ctrlFactory->getPermissionCheckController()->hasPermission(enable) && enable)
        status = "1";

    if (m_notifierAutorization.getString() != status) {
        m_notifierAutorization = status;
        emit sigAuthorisationStatusChanged(status == "1");
    }
    return status;
}
