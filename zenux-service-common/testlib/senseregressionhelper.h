#ifndef SENSEREGRESSIONHELPER_H
#define SENSEREGRESSIONHELPER_H

#include "sensesettings.h"
#include "pcbinterface.h"
#include <QJsonObject>
#include <QList>
#include <functional>

class SenseRegressionHelper
{
public:
    static QString getJsonNumString(int clampTypeNo);

    static QByteArray genJsonConstantValuesAllRanges(const QList<SenseSystem::cChannelSettings*> &channelSettings,
                                                     Zera::cPCBInterface* pcbIFace);

    static void addRangeConstantDataToJson(const QString &rangeName,
                                           const SenseSystem::cChannelSettings *channelSettings,
                                           QJsonObject &range);

    static void setSchnubbel(bool plugged);

    // Write coefficient 0 of the given correction type back with its current
    // value via a real SCPI command and return the raw answer ("ack" / "erraut" / ...).
    static QString probeCoefficientWrite(const QString &channelMName,
                                         const QString &rangeName,
                                         const QString &correctionType);

    static void addCoefficientPermissionDataToJson(const QString &rangeName,
                                                   const SenseSystem::cChannelSettings *channelSettings,
                                                   QJsonObject &range);

    static QByteArray genJsonCoefficientPermissions(const QList<SenseSystem::cChannelSettings*> &channelSettings,
                                                    Zera::cPCBInterface* pcbIFace);

    // Same, but per clamp type: addClamp is called with (clampTypeNo, channelAlias)
    static QByteArray genJsonCoefficientPermissionsForAllClamps(SenseSystem::cChannelSettings *channelSetting,
                                                                const QString &channelAlias,
                                                                Zera::cPCBInterface* pcbIFace,
                                                                std::function<void(int clampTypeNo, const QString &channelAlias)> addClampFunction);
};

#endif // SENSEREGRESSIONHELPER_H
