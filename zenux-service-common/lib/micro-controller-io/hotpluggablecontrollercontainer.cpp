#include "hotpluggablecontrollercontainer.h"
#include <timerfactoryqt.h>

HotPluggableControllerContainer::HotPluggableControllerContainer(const I2cSettingsPtr &i2cSettings,
                                                                 const AbstractFactoryI2cCtrlPtr &ctrlFactory) :
    m_i2cSettings(i2cSettings),
    m_ctrlFactory(ctrlFactory)
{
}

void HotPluggableControllerContainer::startActualizeEmobControllers(quint16 bitmaskAvailable,
                                                                    const cSenseSettingsPtr &senseSettings,
                                                                    int msWaitForApplicationStart)
{
    const auto channelsSettings = senseSettings->getChannelSettings();
    for(const auto channelSettings : channelsSettings) {
        int ctrlChannel = channelSettings->m_nCtrlChannel;
        qint8 plugBitNo = channelSettings->m_nPluggedBit;
        if(plugBitNo < 0)
            continue;
        quint16 bmask = (1 << plugBitNo);
        if (bitmaskAvailable & bmask) {
            if(!isChannelKnown(ctrlChannel))
                startAddingController(ctrlChannel,
                                      channelSettings->m_nameMx,
                                      channelSettings->m_nMuxChannelNo,
                                      msWaitForApplicationStart,
                                      0);
        }
        else {
            if(m_ChannelsWithoutController.contains(ctrlChannel)) {
                qInfo("Remove no-controller (clamp) on channel %i", ctrlChannel);
                m_ChannelsWithoutController.remove(ctrlChannel);
            }
            if(m_pendingBootloaderStoppers.contains(ctrlChannel)) {
                qInfo("Remove pending/not yet booted controller on channel %i", ctrlChannel);
                m_pendingBootloaderStoppers.remove(ctrlChannel);
            }
            if(m_pendingProbeRetries.contains(ctrlChannel)) {
                qInfo("Remove pending controller probe on channel %i", ctrlChannel);
                m_pendingProbeRetries.remove(ctrlChannel);
            }
            if(m_controllers.contains(ctrlChannel)) {
                qInfo("Remove controller on channel %i", ctrlChannel);
                m_controllers.remove(ctrlChannel);
                emit sigControllersChanged();
            }
        }
    }
}

HotControllerMap HotPluggableControllerContainer::getCurrentControllers()
{
    HotControllerMap ctrlMap;
    for (const auto &controller : qAsConst(m_controllers))
        ctrlMap[controller.channelMName] = controller.controllers;
    return ctrlMap;
}

void HotPluggableControllerContainer::startAddingController(int ctrlChannel,
                                                            const QString &channelMName,
                                                            qint8 muxChannelNo,
                                                            int msWaitForApplicationStart,
                                                            int probeAttempt)
{
    I2cCtlBootloaderStopperPtr bootStopper = std::make_shared<I2cCtlBootloaderStopper>(m_ctrlFactory,
                                                                                       ctrlChannel,
                                                                                       muxChannelNo);
    connect(bootStopper.get(), &I2cCtlBootloaderStopper::sigAssumeBootloaderStopped,
            this, &HotPluggableControllerContainer::onBootloaderStopAssumed);
    m_pendingBootloaderStoppers[ctrlChannel] =
        PendingChannelInfo{ bootStopper, channelMName, muxChannelNo, msWaitForApplicationStart, probeAttempt };
    bootStopper->stopBootloader(msWaitForApplicationStart);
}

void HotPluggableControllerContainer::startProbeRetry(int ctrlChannel,
                                                      const QString &channelMName,
                                                      qint8 muxChannelNo,
                                                      int msWaitForApplicationStart,
                                                      int probeAttempt)
{
    // Timers are stopped and released by deleteLater: A retry entry is taken
    // out of the map while its timer is emitting sigExpired.
    std::shared_ptr<TimerTemplateQt> retryTimer(TimerFactoryQt::createSingleShot(EmobProbeRetryIntervalMs).release(),
                                                [](TimerTemplateQt *timer) {
        timer->stop();
        timer->deleteLater();
    });
    connect(retryTimer.get(), &TimerTemplateQt::sigExpired, this, [=]() {
        onProbeRetryTimer(ctrlChannel);
    });
    m_pendingProbeRetries[ctrlChannel] =
        PendingProbeRetry{ retryTimer, channelMName, muxChannelNo, msWaitForApplicationStart, probeAttempt };
    retryTimer->start();
}

void HotPluggableControllerContainer::onProbeRetryTimer(int ctrlChannel)
{
    if(!m_pendingProbeRetries.contains(ctrlChannel))
        return;
    PendingProbeRetry retry = m_pendingProbeRetries.take(ctrlChannel);
    startAddingController(ctrlChannel,
                          retry.channelMName,
                          retry.m_nMuxChannelNo,
                          retry.m_msWaitForApplicationStart,
                          retry.m_probeAttempt);
}

bool HotPluggableControllerContainer::isChannelKnown(int ctrlChannel)
{
    return
            m_pendingBootloaderStoppers.contains(ctrlChannel) ||
            m_pendingProbeRetries.contains(ctrlChannel) ||
            m_controllers.contains(ctrlChannel) ||
            m_ChannelsWithoutController.contains(ctrlChannel);
}

void HotPluggableControllerContainer::onBootloaderStopAssumed(int ctrlChannel)
{
    qInfo("Bootloader assumed inactive now on channel %i.", ctrlChannel);
    if(m_pendingBootloaderStoppers.contains(ctrlChannel)) {
        qint8 muxChannelNo = m_pendingBootloaderStoppers[ctrlChannel].m_nMuxChannelNo;
        qInfo("Read controller version on channel %i / mux channel %i...", ctrlChannel, muxChannelNo);
        I2cCtrlCommonInfoPtrShared commonCtrl = m_ctrlFactory->getCommonInfoController(
            AbstractFactoryI2cCtrl::CTRL_TYPE_EMOB,
            muxChannelNo);
        PendingChannelInfo channelInfo = m_pendingBootloaderStoppers.take(ctrlChannel);
        QString version;
        ZeraMControllerIo::atmelRM result = commonCtrl->readCTRLVersion(version);
        if(result == ZeraMControllerIo::cmddone && !version.isEmpty()) {
            if(channelInfo.m_probeAttempt > 0)
                qInfo("Controller on channel %i answered after %i retries",
                      ctrlChannel, channelInfo.m_probeAttempt);
            qInfo("Version %s read for controller channel %i / mux channel %i",
                  qPrintable(version), ctrlChannel, muxChannelNo);
            I2cCtrlEMOBPtr emobCtrl = m_ctrlFactory->getEmobController(muxChannelNo);
            if (emobCtrl) {
                QString instrumentSubType;
                result = emobCtrl->readEmobInstrumentSubType(instrumentSubType);
                if(result == ZeraMControllerIo::cmddone && !instrumentSubType.isEmpty()) {
                    qInfo("Instrument type read: '%s'. Add controller on channel %i / mux channel %i",
                          qPrintable(instrumentSubType), ctrlChannel, muxChannelNo);
                    HotControllers controllers{commonCtrl, emobCtrl};
                    m_controllers[ctrlChannel] = {channelInfo.channelMName, controllers};
                    emit sigControllersChanged();
                }
            }
        }
        else if(channelInfo.m_probeAttempt * EmobProbeRetryIntervalMs < EmobProbeRetryTimeoutMs) {
            // EMOB controllers might still be starting (e.g on power-on at boot)
            if(channelInfo.m_probeAttempt == 0)
                qInfo("No version for channel %i - retry for up to %ims before assuming clamp only",
                      ctrlChannel, EmobProbeRetryTimeoutMs);
            startProbeRetry(ctrlChannel,
                            channelInfo.channelMName,
                            channelInfo.m_nMuxChannelNo,
                            channelInfo.m_msWaitForApplicationStart,
                            channelInfo.m_probeAttempt + 1);
        }
        else {
            qInfo("No version for channel %i - assume clamp only", ctrlChannel);
            m_ChannelsWithoutController.insert(ctrlChannel);
        }
    }
}
