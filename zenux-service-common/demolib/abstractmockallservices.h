#ifndef ABSTRACTMOCKALLSERVICES_H
#define ABSTRACTMOCKALLSERVICES_H

#include <QStringList>
#include "hotpluggablecontrollercontainer.h"
#include "clamptypebasics.h"

class AbstractMockAllServices
{
public:
    virtual ~AbstractMockAllServices() = default;

    // It's all about hotplug:
    // Full functional methods
    struct hotplugI2cBus {
        QString controllerName;
        QVector<QByteArray> emobDataReceived = QVector<QByteArray>(MaxHotControllerCount);
        ClampTypeBasics::ClampTypes clamp = ClampTypeBasics::undefined;
        hotplugI2cBus() = default;
        hotplugI2cBus(const QString &controllerName, ClampTypeBasics::ClampTypes clamp) {
            this->controllerName = controllerName;
            this->clamp = clamp;
        }
    };
    typedef QMap<QString, hotplugI2cBus> ChannelAliasHotplugDeviceNameMap;
    virtual void fireHotplugInterrupt(const ChannelAliasHotplugDeviceNameMap &deviceMap) = 0;
    virtual ChannelAliasHotplugDeviceNameMap getCurrentHotplugMap() const = 0;
    virtual cSenseSettingsPtr getSenseSettings() = 0;

    // Convenience methods
    virtual void addStandardEmobControllers(const QStringList &channelAliases) = 0;
    struct clampParam {
        QString channelAlias;
        ClampTypeBasics::ClampTypes clamp = ClampTypeBasics::undefined;
    };
    virtual void removeAllHotplugDevices() = 0;
    virtual void addClamps(const QList<clampParam> &clampParams) = 0;
};

#endif // ABSTRACTMOCKALLSERVICES_H
