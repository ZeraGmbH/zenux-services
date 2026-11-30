#ifndef COM5003D_H
#define COM5003D_H

#include "abstracteepromi2cfactory.h"
#include "servicestatusinterface.h"
#include "pcbserver.h"
#include "abstractfactorydevicenodepcb.h"
#include "abstractfactoryi2cctrl.h"
#include "rmconnection.h"
#include "senseinterfacecommon.h"
#include "foutsettings.h"
#include "abstractctrlheartbeatwait.h"
#include "settingscontainer.h"
#include <QStateMachine>
#include <QState>
#include <QTimer>

class Com5003SystemInterface;
class cSamplingInterface;
class FOutGroupResourceAndInterface;
class SystemInfo;


class cCOM5003dServer: public PCBServer
{
    Q_OBJECT

public:
    explicit cCOM5003dServer(SettingsContainerPtr settings,
                             const AbstractFactoryI2cCtrlPtr &ctrlFactory,
                             const AbstractFactoryDeviceNodePcbPtr &zdspSupportFactory,
                             const AbstractEepromI2cFactoryPtr &adjMemFactory,
                             const VeinTcp::AbstractTcpNetworkFactoryPtr &tcpNetworkFactory,
                             const AbstractChannelRangeFactoryPtr &channelRangeFactory);
    ~cCOM5003dServer();
    QString getCtrlDeviceNode();
    static const ServerParams defaultParams;

    void init();

signals:
    void abortInit();
    void confStarting();
    void confFinished();
    void atmelProgrammed();
    void atmelRunning();
    void sigServerIsSetUp();

private slots:
    void doConfiguration();
    void programAtmelFlash();
    void doWait4Atmel();
    void onAtmelRunning();
    void doSetupServerWithAtmelRunning();
    void doCloseServer();
    void doConnect2RM();
    void connect2RMError();
    void doIdentAndRegister();
    void onResourceReady();
    void onNewSchnubbelState(bool permissionGranted);
private:
    void setupInterfacesRequiresAtmelRunning(AbstractChannelRangeFactoryPtr channelRangeFactory);
    void setupMicroControllerIo();
    void setInitialPllChannel();

    AbstractFactoryI2cCtrlPtr m_ctrlFactory;
    AbstractFactoryDeviceNodePcbPtr m_zdspSupportFactory;
    AbstractEepromI2cFactoryPtr m_adjMemFactory;
    AbstractChannelRangeFactoryPtr m_channelRangeFactory;

    SystemInfo* m_pSystemInfo = nullptr;

    ServiceStatusInterface* m_pStatusInterface = nullptr;
    FOutSettings* m_foutSettings = nullptr;

    Com5003SystemInterface* m_pSystemInterface = nullptr;
    SenseInterfaceCommon* m_pSenseInterface = nullptr;
    cSamplingInterface* m_pSamplingInterface = nullptr;
    FOutGroupResourceAndInterface* m_foutInterface = nullptr;
    RMConnection* m_pRMConnection = nullptr;
    int m_pendingResources = 0;

    QStateMachine* m_pInitializationMachine = nullptr;
    QState* m_stateconnect2RM = nullptr;
    QState* m_stateconnect2RMError = nullptr;
    QState* m_stateSendRMIdentAndRegister = nullptr;
    AbstractCtrlHeartbeatWaitPtr m_ctrlHeartbeatWait;
    int m_nFPGAfd;
    int m_retryRMConnect;
    QTimer m_retryTimer;
};


#endif
