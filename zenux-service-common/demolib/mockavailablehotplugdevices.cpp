#include "mockavailablehotplugdevices.h"
#include "clamptypebasics.h"

QMap<QString, AbstractMockAllServices::hotplugI2cBus> MockAvailableHotplugDevices::m_availableHotDeviceMap;

QStringList MockAvailableHotplugDevices::getAvailableDeviceNames()
{
    initMap();
    return m_availableHotDeviceMap.keys();
}

AbstractMockAllServices::hotplugI2cBus MockAvailableHotplugDevices::getHotDevices(const QString &hotplugName, const QString &channelAlias)
{
    initMap();
    AbstractMockAllServices::hotplugI2cBus device = m_availableHotDeviceMap.value(hotplugName);

    // We can adjust what was build more - for now a simple guess...
    if (channelAlias != "IAUX" && device.controllerName != "MT650e")
        device.controllerName = "";

    return device;
}

void MockAvailableHotplugDevices::initMap()
{
    if (!m_availableHotDeviceMap.isEmpty())
        return;

    m_availableHotDeviceMap["--"] = AbstractMockAllServices::hotplugI2cBus();
    for (int clampType = ClampTypeBasics::undefined+1; clampType<ClampTypeBasics::anzCL; ++clampType) {
        const QString deviceName = ClampTypeBasics::getClampTypeName(clampType);
        if (deviceName.startsWith("EMOB", Qt::CaseInsensitive))
            m_availableHotDeviceMap[deviceName] = AbstractMockAllServices::hotplugI2cBus{deviceName, ClampTypeBasics::ClampTypes(clampType)};
        else
            m_availableHotDeviceMap[deviceName] = AbstractMockAllServices::hotplugI2cBus{"", ClampTypeBasics::ClampTypes(clampType)};
    }
    m_availableHotDeviceMap["MT650e"] = AbstractMockAllServices::hotplugI2cBus{"MT650e", ClampTypeBasics::undefined};
}
