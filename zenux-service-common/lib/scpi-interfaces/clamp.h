#ifndef CLAMP_H
#define CLAMP_H

#include "senseinterfacecommon.h"
#include "pcbserver.h"
#include "adjustmentxmlimportexporttemplate.h"
#include "adjustmenteepromreadwrite.h"
#include <QList>
#include <QDateTime>
#include <QDomElement>

static const QString ClampDefaultSerNo = QStringLiteral("1234567890");
static const QString ClampDefaultVersion = QStringLiteral("unknown");

class cClamp: public AdjustmentXmlImportExportTemplate, public ScpiConnection
{
public:
    enum ClampTypes // APPEND NEW TYPES AT BOTTOM
    {
        undefined,
        CL120A,
        CL300A,
        CL1000A,
        EMOB32,
        EMOB200DC,
        EMOB80,
        RC3000,
        CL200ADC1000VDC, // LEM
        CL1000VDC,

        CL8ADC1000VDC,  // TESLA
        CL800ADC1000VDC,

        EMOB500DC,

        CL8ADC1400VDC,  // VDE
        CL800ADC1400VDC,
        CL1400VDC,

        CL1200ADC1400VDC, // LEM-3

        EMOB750DC,
        EMOB500_01DC, // EMOB 750 as EMOB 500

        anzCL
    };
    cClamp(PCBServer *server,
           SenseInterfaceCommon *senseInterface,
           const SenseSystem::cChannelSettings *chSettings,
           EepromI2cDeviceInterfacePtr adjMemory,
           quint8 ctrlChannelSecondary);
    virtual ~cClamp();

    static ClampTypes readClampType(AdjustmentEepromReadWrite &eepromReadWrite);
    static bool isValidClampType(quint8 type);
    static QString getClampTypeName(quint8 type);

    void initSCPIConnection(const QString &leadingNodes);
    virtual QString exportXMLString(int indent = 1) override;

    const SenseSystem::cChannelSettings *getChannelSettings() const;
    QString getChannelName() const;
    QString getChannelNameSecondary() const;
    QString getSerial();
    bool importXMLDocument(QDomDocument *qdomdoc, bool ignoreType);
    static bool importXmlForSerialNo(QDomDocument *qdomdoc, QString &serialNo);
    bool exportClampAdjData(QDateTime dateTimeWrite);
    bool importClampAdjData();

protected:
    void executeProtoScpi(int cmdCode, const ProtonetCommandPtr &protoCmd) override;
    bool importXMLDocument(QDomDocument* qdomdoc) override;

private:
    static SenseRangeCommon* getRangeStatic(const QString &name,
                                            const QList<SenseRangeCommon *> &rangeList,
                                            const QList<SenseRangeCommon *> &rangeListSecondary);
    static bool importXMLDocumentStatic(QDomDocument *qdomdoc, bool ignoreType,
                                        quint8 clamptype, QString &serialNo, QString &version,
                                        const QList<SenseRangeCommon *> &rangeList, const QList<SenseRangeCommon *> &rangeListSecondary);
    bool isValidType();
    void initClamp(quint8 type);
    void addSense();
    void addSenseInterface();
    void addSystAdjInterface();
    void addSystAdjInterfaceChannel(const QString &channelName);
    void createLEM1000VRanges(const PermissionStructAdj &permissions);
    void createVDE1400VRanges(const PermissionStructAdj &permissions);
    SenseRangeCommon* getRange(const QString &name);
    void removeAllRanges();
    void exportRangeXml(QDomDocument &justqdom, QDomElement &typeTag, SenseRangeCommon *range);
    quint8 getAdjStatus();

    QString scpiReadWriteSerial(QString &scpi);
    QString scpiReadWriteVersion(QString &scpi);
    QString scpiReadWriteType(QString &scpi);
    QString scpiReadName(QString &scpi);
    QString scpiWriteFlash(QString &scpi);
    QString scpiReadFlash(QString &scpi);
    QString scpiResetFlash(QString &scpi);
    QString scpiReadChksum(QString &scpi);
    QString scpiWriteXML(QString &scpi);
    QString scpiReadXML(QString &scpi);
    QString scpiReadAdjStatus(QString &scpi);

    SenseInterfaceCommon *m_pSenseInterface = nullptr;
    const SenseSystem::cChannelSettings *m_chSettings;
    QList<SenseRangeCommon*> m_RangeList;
    QList<SenseRangeCommon*> m_RangeListSecondary;
    QString m_sChannelNameSecondary;

    quint8 m_nCtrlChannelSecondary;
    QString m_sSerial =  ClampDefaultSerNo;
    QString m_sVersion = ClampDefaultVersion;
    quint8 m_nType = undefined;
    quint32 m_nFlags = 0; // for future purpose
    QDateTime m_AdjDateTime;
    AdjustmentEepromReadWrite m_adjReadWrite;
};

#endif // CLAMP_H
