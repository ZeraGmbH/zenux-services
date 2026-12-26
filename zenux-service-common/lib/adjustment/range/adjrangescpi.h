#ifndef ADJRANGESCPI_H
#define ADJRANGESCPI_H

#include "adjdatarange.h"
#include "scpiconnection.h"
#include "permissionfunctions.h"
#include "adjdataitemscpi.h"
#include <QDataStream>
#include <functional>
#include <memory>

// AdjustScpiValueFormatter(Factory) will go once we found a common format tested
// on all adjustment environments
struct AdjustScpiValueFormatter
{
    std::function<QString(double)> m_gainScpiFormatter;
    std::function<QString(double)> m_phaseScpiFormatter;
    std::function<QString(double)> m_offsetScpiFormatter;
    int m_correctionExportDigits;
};

class AdjustScpiValueFormatterFactory
{
public:
    static std::unique_ptr<AdjustScpiValueFormatter> createMt310s2AdjFormatter();
    static std::unique_ptr<AdjustScpiValueFormatter> createCom5003AdjFormatter();
};

class AdjRangeScpi : public ScpiConnection
{
    Q_OBJECT
public:
    AdjRangeScpi(const std::shared_ptr<cSCPI> &scpiInterface,
                 std::unique_ptr<AdjustScpiValueFormatter> adjustmentFormatter,
                 const PermissionStructAdj &permissions = PermissionStructAdj());
    void initSCPIConnection(const QString &leadingNodes);

    void setAdjGroupData(const AdjDataRange &groupData);
    AdjDataRange getAdjGroupData();

    AdjDataItemScpi* getAdjInterface(const QString &name);

    double getGainCorrectionSingle(double par);
    double getPhaseCorrectionSingle(double par);
    double getOffsetCorrectionSingle(double par);

    quint8 getAdjustmentStatus80Mask();
    bool initJustData();
    bool computeJustData();

protected:
    void executeProtoScpi(int cmdCode, const ProtonetCommandPtr &protoCmd) override;
    virtual double getGainCorrectionTotal(double par);
    virtual double getPhaseCorrectionTotal(double par);
    virtual double getOffsetCorrectionTotal(double par);
    virtual double getClampCvRatio() const { return 1.0; }

private:
    QString scpiQueryGainCorrectionTotal(const QString &scpiInput);
    QString scpiQueryGainCorrectionSingle(const QString &scpiInput);
    QString scpiQueryPhaseCorrectionTotal(const QString &scpiInput);
    QString scpiQueryPhaseCorrectionSingle(const QString &scpiInput);
    QString scpiQueryOffsetCorrectionTotal(const QString &scpiInput);
    QString scpiQueryOffsetCorrectionSingle(const QString &scpiInput);
    QString scpiQueryStatus(const QString &scpiInput);
    QString scpiCmdComputeJustData(const QString &scpiInput);
    QString scpiCmdInitJustData(const QString &scpiInput); // done in Adjustmentmodule - left for compatibility
    QString scpiQueryCvRatio(const QString &scpiInput);

    AdjDataRange m_adjGroupData;
    AdjDataItemScpi m_gainCorrection;
    AdjDataItemScpi m_phaseCorrection;
    AdjDataItemScpi m_offsetCorrection;
    std::unique_ptr<AdjustScpiValueFormatter> m_scpiQueryFormatter;
    PermissionStructAdj m_permissions;
};

#endif
