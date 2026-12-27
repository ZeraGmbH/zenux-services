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

    // JSON for the current schnubbel state only. The caller sets the state
    // with setSchnubbel() before calling; this does not touch it.
    static QByteArray genJsonCoefficientPermissions(const QList<SenseSystem::cChannelSettings*> &channelSettings,
                                                    Zera::cPCBInterface* pcbIFace);

    // Same, but per clamp type: addClamp is called with (clampTypeNo, channelAlias)
    // before each clamp's ranges are probed. It must first remove any clamp
    // plugged by a previous iteration (e.g. removeAllClamps) so exactly one
    // clamp is plugged at a time. No clamp may be plugged when this is called
    // (the tests' cleanup() removes all clamps), and the last clamp stays
    // plugged on return for the same reason.
    // Only clamp ranges are dumped: ranges already present without a clamp
    // (internal ranges) are covered by genJsonCoefficientPermissions.
    // The caller sets the schnubbel state with setSchnubbel() before calling;
    // this does not touch it.
    static QByteArray genJsonCoefficientPermissionsForAllClamps(SenseSystem::cChannelSettings *channelSetting,
                                                                const QString &channelAlias,
                                                                Zera::cPCBInterface* pcbIFace,
                                                                std::function<void(int clampTypeNo, const QString &channelAlias)> addClamp);
};

#endif // SENSEREGRESSIONHELPER_H
