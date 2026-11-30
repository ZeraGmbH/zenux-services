#ifndef TEST_AUTHORIZATIONNOTIFIER_H
#define TEST_AUTHORIZATIONNOTIFIER_H

#include "servicestatusinterface.h"
#include "testpcbservernotifications.h"
#include "abstractadjstatus.h"
#include <memory.h>

class test_authorizationnotifier : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase();
    void initTestCase_data();
    void init();
    void cleanup();

    void findPCBServerScpiObject();
    void findStatusInterfaceScpiObject();

    void getInitialAuthoStatus();
    void getNotiferId();

    void notifyAuthoStatusEnabled();
    void notifyAuthoStatusEnabledDisabled();

    void unregisteredNotifierAuthoStatusEnabled();
    void noNotificationAuthoStatusEnabled();

    void interfaceInitialNoSchnubbel();
    void interfaceNotifyAuthoStatusEnabled();
private:
    QString getAuthoStatus();

    std::unique_ptr<TestPcbServerNotifications> m_pcbServerTest;
    I2cCtrlEepromPermissionPtr m_PermissionCtrl;
    AbstractAdjStatus *m_adjustmentStatusNull = nullptr;
    ServiceStatusInterface *m_serviceStatusInterface = nullptr;
};

#endif // TEST_AUTHORIZATIONNOTIFIER_H
