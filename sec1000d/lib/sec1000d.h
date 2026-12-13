#ifndef SEC1000D_H
#define SEC1000D_H

#include "pcbserver.h"
#include "sectestinterface.h"
#include "settingscontainer.h"
#include "abstractfactorydevicenodesec.h"
#include <QTimer>

class QStateMachine;
class QState;
class QSocketNotifier;
class SecCalculatorSettings;
class SecInputSettings;
class Sec1000StatusInterface;
class Sec1000SystemInterface;
class SecMainAndChannelInterface;
class SecChannel;
class Sec1000SystemInfo;

#define ServerName "sec1000d"
#define ServerVersion "V1.00"

class cSEC1000dServer : public PCBServer
{
    Q_OBJECT
public:
    static const int Com5003EcUnitCount;
    static const int Mtxxxs2EcUnitCount;
    explicit cSEC1000dServer(SettingsContainerPtr settings,
                             int ecUnitCount,
                             const AbstractFactoryDeviceNodeSecPtr &zdspSupportFactory,
                             const VeinTcp::AbstractTcpNetworkFactoryPtr &tcpNetworkFactory);
    ~cSEC1000dServer();
    QString getServerVersion();
    QString getSecDeviceNode();
    int getEcUnitsAvailable() const;
    int getEcUnitsOccupied() const;
    static const ServerParams defaultParams;

signals:
    void abortInit();
    void confStarting();
    void confFinished();
    void sigServerIsSetUp();

private slots:
    void SECIntHandler(int);
    void doSetupServer();
    void doCloseServer();
    void onProtobufDisconnect(VeinTcp::TcpPeer *peer) override;
private:
    void doConfiguration(int ecUnitCount);
    void init();
    void earlySetup();
    AbstractFactoryDeviceNodeSecPtr m_zdspSupportFactory;
    SecCalculatorSettings* m_pECalcSettings = nullptr;
    SecInputSettings* m_pInputSettings = nullptr;

    Sec1000StatusInterface* m_pStatusInterface = nullptr;
    Sec1000SystemInterface* m_pSystemInterface = nullptr;
    SecMainAndChannelInterface* m_pECalculatorInterface = nullptr;
    Sec1000SystemInfo* m_pSystemInfo = nullptr;
    SecTestInterface* m_testInterface = nullptr;

    QStateMachine* m_pInitializationMachine = nullptr;
    QSocketNotifier* m_pNotifier = nullptr;
};


#endif
