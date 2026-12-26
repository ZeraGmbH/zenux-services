#include "senseregressionhelper.h"
#include "clamptypebasics.h"
#include "controllerpersitentdata.h"
#include "scpisingletransactionblocked.h"
#include <timemachineobject.h>
#include <QSignalSpy>
#include <QSet>
#include <QJsonDocument>
#include <QJsonArray>

static const QString JsonNameStr = QStringLiteral("name");
static const QString JsonGainStr = QStringLiteral("gain");
static const QString JsonPhaseStr = QStringLiteral("phase");
static const QString JsonOffsetStr = QStringLiteral("offset");
static const QString JsonWithSchnubbelStr = QStringLiteral("withSchnubbel");
static const QString JsonWithoutSchnubbelStr = QStringLiteral("withoutSchnubbel");
static const QString JsonAliasStr = QStringLiteral("alias");
static const QString JsonAvailStr = QStringLiteral("avail");
static const QString JsonUrValStr = QStringLiteral("urval");
static const QString JsonRejectionStr = QStringLiteral("rejection");
static const QString JsonOvRejectionStr = QStringLiteral("ovrejection");
static const QString JsonAdcRejectionStr = QStringLiteral("adcrejection");
static const QString JsonAdjustStatusFlags = QStringLiteral("adjuststatusflags");
static const QString JsonAdjustControllerSelection = QStringLiteral("ctrlselection");
static const QString JsonAdjustClampCvRatio = QStringLiteral("clampcvratio");

QString SenseRegressionHelper::getJsonNumString(int clampTypeNo)
{
    return "clamp_type_no_" + (QString("0000") + QString("%1").arg(clampTypeNo)).right(4);
}

void SenseRegressionHelper::addRangeConstantDataToJson(const QString &rangeName,
                                                       const SenseSystem::cChannelSettings *channelSettings,
                                                       QJsonObject &range)
{
    range.insert(JsonNameStr, rangeName);

    QString channelName = channelSettings->m_nameMx;

    // stolen from cPCBInterfacePrivate
    QString avail = ScpiSingleTransactionBlocked::query(QString("SENS:%1:%2:AVAIL?").arg(channelName, rangeName));
    range.insert(JsonAvailStr, avail);

    QString urValue = ScpiSingleTransactionBlocked::query(QString("SENS:%1:%2:URVALUE?").arg(channelName, rangeName));
    range.insert(JsonUrValStr, urValue.toDouble());

    QString rejection = ScpiSingleTransactionBlocked::query(QString("SENS:%1:%2:REJECTION?").arg(channelName, rangeName));
    range.insert(JsonRejectionStr, rejection.toDouble());

    QString ovRejection = ScpiSingleTransactionBlocked::query(QString("SENS:%1:%2:OVREJECTION?").arg(channelName, rangeName));
    range.insert(JsonOvRejectionStr, ovRejection.toDouble());

    QString adcRejection = ScpiSingleTransactionBlocked::query(QString("SENS:%1:%2:ADCREJECTION?").arg(channelName, rangeName));
    range.insert(JsonAdcRejectionStr, adcRejection.toDouble());

    QString adjustStatusFlags = ScpiSingleTransactionBlocked::query(QString("SENS:%1:%2:TYPE?").arg(channelName, rangeName));
    range.insert(JsonAdjustStatusFlags, adjustStatusFlags);

    QString ctrlSelectionNum = ScpiSingleTransactionBlocked::query(QString("SENS:%1:%2:CTRLSELECTION?").arg(channelName, rangeName));
    range.insert(JsonAdjustControllerSelection, ctrlSelectionNum);

    QString ctrlClampCvRatio = ScpiSingleTransactionBlocked::query(QString("SENS:%1:%2:CORRECTION:CVRATIO?").arg(channelName, rangeName));
    range.insert(JsonAdjustClampCvRatio, ctrlClampCvRatio);
}

QByteArray SenseRegressionHelper::genJsonConstantValuesAllRanges(const QList<SenseSystem::cChannelSettings *> &channelSettings,
                                                                 Zera::cPCBInterface* pcbIFace)
{
    QJsonObject jsonAll;
    for(const auto &channelSetting : channelSettings) {
        QSignalSpy responseSpy(pcbIFace, &AbstractServerInterface::serverAnswer);
        pcbIFace->getRangeList(channelSetting->m_nameMx);
        TimeMachineObject::feedEventLoop();

        QJsonArray jsonRanges;
        const QStringList ranges = responseSpy[0][2].toStringList();
        for(const QString &range : ranges) {
            QJsonObject jsonRange;
            SenseRegressionHelper::addRangeConstantDataToJson(range, channelSetting, jsonRange);
            jsonRanges.append(jsonRange);
        }

        QString channelName = channelSetting->m_nameMx;
        if(!channelSetting->m_sAlias1.isEmpty())
            channelName += "/" + channelSetting->m_sAlias1;
        if(!channelSetting->m_sAlias2.isEmpty())
            channelName += "/" + channelSetting->m_sAlias2;
        jsonAll.insert(channelName, jsonRanges);
    }
    QJsonDocument doc(jsonAll);
    return doc.toJson(QJsonDocument::Indented);
}

void SenseRegressionHelper::setSchnubbel(bool plugged)
{
    ControllerPersitentData::getData().m_permission = plugged;
}

QString SenseRegressionHelper::probeCoefficientWrite(const QString &channelMName,
                                                    const QString &rangeName,
                                                    const QString &correctionType)
{
    // Write the current value back: exercises the permission gate without
    // changing any adjustment state.
    QString currentValue = ScpiSingleTransactionBlocked::query(QString("SENS:%1:%2:CORR:%3:COEFFICIENT:0?").arg(channelMName, rangeName, correctionType));
    return ScpiSingleTransactionBlocked::cmd(QString("SENS:%1:%2:CORR:%3:COEFFICIENT:0").arg(channelMName, rangeName, correctionType), currentValue);
}

void SenseRegressionHelper::addCoefficientPermissionDataToJson(const QString &rangeName,
                                                               const SenseSystem::cChannelSettings *channelSettings,
                                                               QJsonObject &range)
{
    range.insert(JsonNameStr, rangeName);
    const QString channelName = channelSettings->m_nameMx;
    range.insert(JsonGainStr, probeCoefficientWrite(channelName, rangeName, QStringLiteral("GAIN")));
    range.insert(JsonPhaseStr, probeCoefficientWrite(channelName, rangeName, QStringLiteral("PHASE")));
    range.insert(JsonOffsetStr, probeCoefficientWrite(channelName, rangeName, QStringLiteral("OFFSET")));
}

static QString coefficientPermissionChannelKey(const SenseSystem::cChannelSettings *channelSetting)
{
    QString channelName = channelSetting->m_nameMx;
    if(!channelSetting->m_sAlias1.isEmpty())
        channelName += "/" + channelSetting->m_sAlias1;
    if(!channelSetting->m_sAlias2.isEmpty())
        channelName += "/" + channelSetting->m_sAlias2;
    return channelName;
}

static QStringList getCoefficientPermissionRangeList(Zera::cPCBInterface* pcbIFace, const QString &channelMName)
{
    QSignalSpy responseSpy(pcbIFace, &AbstractServerInterface::serverAnswer);
    pcbIFace->getRangeList(channelMName);
    TimeMachineObject::feedEventLoop();
    return responseSpy[0][2].toStringList();
}

static QJsonObject genJsonCoefficientPermissionsForChannelSettings(const QList<SenseSystem::cChannelSettings *> &channelSettings,
                                                                   Zera::cPCBInterface* pcbIFace,
                                                                   const QSet<QString> &skipRanges = {})
{
    QJsonObject jsonAll;
    for(const auto &channelSetting : channelSettings) {
        QJsonArray jsonRanges;
        for(const QString &range : getCoefficientPermissionRangeList(pcbIFace, channelSetting->m_nameMx)) {
            if(skipRanges.contains(range))
                continue;
            QJsonObject jsonRange;
            SenseRegressionHelper::addCoefficientPermissionDataToJson(range, channelSetting, jsonRange);
            jsonRanges.append(jsonRange);
        }
        jsonAll.insert(coefficientPermissionChannelKey(channelSetting), jsonRanges);
    }
    return jsonAll;
}

QByteArray SenseRegressionHelper::genJsonCoefficientPermissions(const QList<SenseSystem::cChannelSettings *> &channelSettings,
                                                                Zera::cPCBInterface* pcbIFace)
{
    QJsonObject jsonAll;
    setSchnubbel(true);
    jsonAll.insert(JsonWithSchnubbelStr, genJsonCoefficientPermissionsForChannelSettings(channelSettings, pcbIFace));
    setSchnubbel(false);
    jsonAll.insert(JsonWithoutSchnubbelStr, genJsonCoefficientPermissionsForChannelSettings(channelSettings, pcbIFace));
    setSchnubbel(true);

    QJsonDocument doc(jsonAll);
    return doc.toJson(QJsonDocument::Indented);
}

QByteArray SenseRegressionHelper::genJsonCoefficientPermissionsForAllClamps(SenseSystem::cChannelSettings *channelSetting,
                                                                            const QString &channelAliasForAddRemoveClamps,
                                                                            Zera::cPCBInterface* pcbIFace,
                                                                            std::function<void(int clampTypeNo, const QString &channelAlias)> addClamp,
                                                                            std::function<void()> removeAllClamps)
{
    // Baseline without any clamp: with-clamp dumps only contain the ranges
    // a clamp adds on top of these (internal ranges belong to the no-clamp dump).
    removeAllClamps();
    const QStringList baselineRanges = getCoefficientPermissionRangeList(pcbIFace, channelSetting->m_nameMx);
    const QSet<QString> skipRanges(baselineRanges.begin(), baselineRanges.end());

    QJsonObject jsonAll;
    for(bool withSchnubbel : {true, false}) {
        setSchnubbel(withSchnubbel);
        QJsonObject jsonByClamp;
        for(int clampTypeNo = ClampTypeBasics::undefined+1; clampTypeNo<ClampTypeBasics::anzCL; clampTypeNo++) { // all clamp types
            addClamp(clampTypeNo, channelAliasForAddRemoveClamps);
            jsonByClamp.insert(ClampTypeBasics::getClampTypeName(clampTypeNo),
                               genJsonCoefficientPermissionsForChannelSettings(QList<SenseSystem::cChannelSettings*>{channelSetting}, pcbIFace, skipRanges));
            removeAllClamps();
        }
        jsonAll.insert(withSchnubbel ? JsonWithSchnubbelStr : JsonWithoutSchnubbelStr, jsonByClamp);
    }
    setSchnubbel(true);

    QJsonDocument doc(jsonAll);
    return doc.toJson(QJsonDocument::Indented);
}
