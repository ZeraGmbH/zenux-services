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

    // JSON with top-level "withSchnubbel" / "withoutSchnubbel" sections.
    static QByteArray genJsonCoefficientPermissions(const QList<SenseSystem::cChannelSettings*> &channelSettings,
                                                    Zera::cPCBInterface* pcbIFace);

    // Same, but per clamp type: addClamp is called with (clampTypeNo, channelAlias)
    // before each clamp's ranges are probed, removeAllClamps after.
    // Only clamp ranges are dumped: ranges already present without a clamp
    // (internal ranges) are covered by genJsonCoefficientPermissions.
    static QByteArray genJsonCoefficientPermissionsForAllClamps(SenseSystem::cChannelSettings *channelSetting,
                                                                const QString &channelAliasForAddRemoveClamps,
                                                                Zera::cPCBInterface* pcbIFace,
                                                                std::function<void(int clampTypeNo, const QString &channelAlias)> addClamp,
                                                                std::function<void()> removeAllClamps);
};

#endif // SENSEREGRESSIONHELPER_H
