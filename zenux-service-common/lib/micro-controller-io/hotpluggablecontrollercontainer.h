#ifndef HOTPLUGGABLECONTROLLERCONTAINER_H
#define HOTPLUGGABLECONTROLLERCONTAINER_H

#include "abstractfactoryi2cctrl.h"
#include "emobdefinitions.h"
#include "i2csettings.h"
#include "sensesettings.h"
#include <i2cctlbootloaderstopper.h>
#include <QMap>
#include <QSet>
#include <QVector>
#include <memory>

constexpr int MaxHotControllerCount = 4;

// After power-on, EMOB controllers do not answer for some seconds: Their
// bootloader leaves on its own and the application is not yet up. Probes
// failing in that gap are retried before we assume a clamp without controller.
constexpr int EmobProbeRetryIntervalMs = 500;
constexpr int EmobProbeRetryTimeoutMs = 10000;

struct HotControllers
{
    I2cCtrlCommonInfoPtrShared m_commonController;
    I2cCtrlEMOBPtr m_emobController;
};
typedef QMap<QString /*channelMName*/, HotControllers> HotControllerMap;

class HotPluggableControllerContainer : public QObject
{
    Q_OBJECT
public:
    HotPluggableControllerContainer(const I2cSettingsPtr &i2cSettings,
                                    const AbstractFactoryI2cCtrlPtr &ctrlFactory);
    void startActualizeEmobControllers(quint16 bitmaskAvailable,
                                       const cSenseSettingsPtr &senseSettings,
                                       int msWaitForApplicationStart);
    HotControllerMap getCurrentControllers();
signals:
    void sigControllersChanged();

private slots:
    void onBootloaderStopAssumed(int ctrlChannel);
private:
    void startAddingController(int ctrlChannel,
                               const QString &channelMName,
                               qint8 muxChannelNo,
                               int msWaitForApplicationStart,
                               int probeAttempt);
    void startProbeRetry(int ctrlChannel,
                         const QString &channelMName,
                         qint8 muxChannelNo,
                         int msWaitForApplicationStart,
                         int probeAttempt);
    void onProbeRetryTimer(int ctrlChannel);
    bool isChannelKnown(int ctrlChannel);

    const I2cSettingsPtr m_i2cSettings;
    AbstractFactoryI2cCtrlPtr m_ctrlFactory;
    struct NamedHotControllers {
        QString channelMName;
        HotControllers controllers;
    };
    QMap<int /* ctrlChannel */, NamedHotControllers> m_controllers;
    struct PendingChannelInfo
    {
        I2cCtlBootloaderStopperPtr m_BootloaderStopper;
        QString channelMName;
        qint8 m_nMuxChannelNo;
        int m_msWaitForApplicationStart;
        int m_probeAttempt;
    };
    QMap<int /* ctrlChannel */, PendingChannelInfo> m_pendingBootloaderStoppers;
    struct PendingProbeRetry
    {
        std::shared_ptr<TimerTemplateQt> m_retryTimer;
        QString channelMName;
        qint8 m_nMuxChannelNo;
        int m_msWaitForApplicationStart;
        int m_probeAttempt;
    };
    QMap<int /* ctrlChannel */, PendingProbeRetry> m_pendingProbeRetries;
    QSet<int /* ctrlChannel */> m_ChannelsWithoutController; /* e.g clamps */
};

typedef std::shared_ptr<HotPluggableControllerContainer> HotPluggableControllerContainerPtr;

#endif // HOTPLUGGABLECONTROLLERCONTAINER_H
