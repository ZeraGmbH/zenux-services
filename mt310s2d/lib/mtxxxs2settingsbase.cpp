#include "mtxxxs2settingsbase.h"
#include "mt310s2dglobal.h"
#include <zenuxdeviceinfo.h>

SettingsContainerPtr Mtxxxs2SettingsBase::getSettingsContainer(const QString &deviceName)
{
    SettingsContainer::TServiceConfig config = SettingsContainer::getServiceConfig(deviceName);
    ServerParams defaultParams { 8,
                               ServerName,
                               ServerVersion,
                               "/etc/zera/mt310s2d/" + config.xsdFileName,
                               "/etc/zera/mt310s2d/" + config.xmlFileName};
    return std::make_unique<SettingsContainer>(defaultParams);
}
