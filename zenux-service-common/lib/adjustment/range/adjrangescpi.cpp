#include "adjrangescpi.h"
#include "protonetcommand.h"
#include "adjdataitemscpi.h"
#include "zscpi_response_definitions.h"
#include <scpi.h>

std::unique_ptr<AdjustScpiValueFormatter> AdjustScpiValueFormatterFactory::createMt310s2AdjFormatter()
{
    std::unique_ptr<AdjustScpiValueFormatter> adjustmentFormatter = std::make_unique<AdjustScpiValueFormatter>();
    adjustmentFormatter->m_gainScpiFormatter = [](double val) {
        return QString("%1").arg(val);
    };
    adjustmentFormatter->m_phaseScpiFormatter = [](double val) {
        return QString("%1").arg(val);
    };
    adjustmentFormatter->m_offsetScpiFormatter = [](double val) {
        return QString("%1").arg(val);
    };
    adjustmentFormatter->m_correctionExportDigits = 6;
    return adjustmentFormatter;
}

std::unique_ptr<AdjustScpiValueFormatter> AdjustScpiValueFormatterFactory::createCom5003AdjFormatter()
{
    std::unique_ptr<AdjustScpiValueFormatter> adjustmentFormatter = std::make_unique<AdjustScpiValueFormatter>();
    adjustmentFormatter->m_gainScpiFormatter = [](double val) {
        return QString("%1").arg(val, 0, 'f', 8);
    };
    adjustmentFormatter->m_phaseScpiFormatter = [](double val) {
        return QString("%1").arg(val, 0, 'f', 7);
    };
    adjustmentFormatter->m_offsetScpiFormatter = [](double val) {
        return QString("%1").arg(val, 0, 'f', 8);
    };
    adjustmentFormatter->m_correctionExportDigits = 8;
    return adjustmentFormatter;
}


enum ScpiCommands
{
    GainTotal,
    GainSingle,
    PhaseTotal,
    PhaseSingle,
    OffsetTotal,
    OffsetSingle,
    DirectJustStatus,
    DirectJustCompute,
    DirectJustInit,
    CvRatio
};

AdjRangeScpi::AdjRangeScpi(const std::shared_ptr<cSCPI> &scpiInterface,
                           std::unique_ptr<AdjustScpiValueFormatter> adjustmentFormatter,
                           const PermissionStructAdj &permissions) :
    ScpiConnection(scpiInterface),
    m_gainCorrection({m_scpiInterface, permissions.funcAllowAdjGain, adjustmentFormatter->m_correctionExportDigits},
                       &m_adjGroupData.m_gainAdjData),
    m_phaseCorrection({m_scpiInterface, permissions.funcAllowAdjPhase, adjustmentFormatter->m_correctionExportDigits},
                        &m_adjGroupData.m_phasAdjData),
    m_offsetCorrection({m_scpiInterface, permissions.funcAllowAdjOffset, adjustmentFormatter->m_correctionExportDigits},
                         &m_adjGroupData.m_offsAdjData),
    m_scpiQueryFormatter(std::move(adjustmentFormatter)),
    m_permissions(permissions)
{
}

void AdjRangeScpi::initSCPIConnection(const QString &leadingNodes)
{
    const QString adjLeadNodes = appendTrailingColonOnNonEmptyParentNodes(leadingNodes);
    addDelegate(QString("%1CORRECTION").arg(adjLeadNodes), "GAIN", SCPI::CmdwP , m_scpiInterface, GainTotal);
    addDelegate(QString("%1CORRECTION").arg(adjLeadNodes), "ADJGAIN", SCPI::CmdwP , m_scpiInterface, GainSingle);
    addDelegate(QString("%1CORRECTION").arg(adjLeadNodes), "PHASE", SCPI::isCmdwP, m_scpiInterface, PhaseTotal);
    addDelegate(QString("%1CORRECTION").arg(adjLeadNodes), "ADJPHASE", SCPI::isCmdwP, m_scpiInterface, PhaseSingle);
    addDelegate(QString("%1CORRECTION").arg(adjLeadNodes), "OFFSET", SCPI::isCmdwP, m_scpiInterface, OffsetTotal);
    addDelegate(QString("%1CORRECTION").arg(adjLeadNodes), "ADJOFFSET", SCPI::isCmdwP, m_scpiInterface, OffsetSingle);
    addDelegate(QString("%1CORRECTION").arg(adjLeadNodes), "STATUS", SCPI::isQuery, m_scpiInterface, DirectJustStatus);
    addDelegate(QString("%1CORRECTION").arg(adjLeadNodes), "COMPUTE", SCPI::isCmdwP, m_scpiInterface, DirectJustCompute);
    addDelegate(QString("%1CORRECTION").arg(adjLeadNodes), "INIT", SCPI::isCmdwP, m_scpiInterface, DirectJustInit);
    addDelegate(QString("%1CORRECTION").arg(adjLeadNodes), "CVRATIO", SCPI::isCmdwP, m_scpiInterface, CvRatio);

    connect(&m_gainCorrection, &ScpiConnection::cmdExecutionDone, this, &ScpiConnection::cmdExecutionDone);
    m_gainCorrection.initSCPIConnection(QString("%1CORRECTION:GAIN").arg(adjLeadNodes));
    connect(&m_phaseCorrection, &ScpiConnection::cmdExecutionDone, this, &ScpiConnection::cmdExecutionDone);
    m_phaseCorrection.initSCPIConnection(QString("%1CORRECTION:PHASE").arg(adjLeadNodes));
    connect(&m_offsetCorrection, &ScpiConnection::cmdExecutionDone, this, &ScpiConnection::cmdExecutionDone);
    m_offsetCorrection.initSCPIConnection(QString("%1CORRECTION:OFFSET").arg(adjLeadNodes));
}

void AdjRangeScpi::setAdjGroupData(const AdjDataRange &groupData)
{
    m_adjGroupData = groupData;
}

AdjDataRange AdjRangeScpi::getAdjGroupData()
{
    return m_adjGroupData;
}

AdjDataItemScpi *AdjRangeScpi::getAdjInterface(const QString &name)
{
    if (name == "Gain")
        return &m_gainCorrection;
    if (name == "Phase")
        return &m_phaseCorrection;
    if (name == "Offset")
        return &m_offsetCorrection;
    return nullptr;
}

void AdjRangeScpi::executeProtoScpi(int cmdCode, const ProtonetCommandPtr &protoCmd)
{
    switch (cmdCode)
    {
    case GainTotal:
        protoCmd->m_sOutput = scpiQueryGainCorrectionTotal(protoCmd->m_sInput);
        break;
    case GainSingle:
        protoCmd->m_sOutput = scpiQueryGainCorrectionSingle(protoCmd->m_sInput);
        break;
    case PhaseTotal:
        protoCmd->m_sOutput = scpiQueryPhaseCorrectionTotal(protoCmd->m_sInput);
        break;
    case PhaseSingle:
        protoCmd->m_sOutput = scpiQueryPhaseCorrectionSingle(protoCmd->m_sInput);
        break;
    case OffsetTotal:
        protoCmd->m_sOutput = scpiQueryOffsetCorrectionTotal(protoCmd->m_sInput);
        break;
    case OffsetSingle:
        protoCmd->m_sOutput = scpiQueryOffsetCorrectionSingle(protoCmd->m_sInput);
        break;
    case DirectJustStatus:
        protoCmd->m_sOutput = scpiQueryStatus(protoCmd->m_sInput);
        break;
    case DirectJustCompute:
        protoCmd->m_sOutput = scpiCmdComputeJustData(protoCmd->m_sInput);
        break;
    case DirectJustInit:
        protoCmd->m_sOutput = scpiCmdInitJustData(protoCmd->m_sInput);
        break;
    case CvRatio:
        protoCmd->m_sOutput = scpiQueryCvRatio(protoCmd->m_sInput);
        break;
    }
    if (protoCmd->m_bwithOutput)
        emit cmdExecutionDone(protoCmd);
}

QString AdjRangeScpi::scpiQueryGainCorrectionTotal(const QString &scpiInput)
{
    cSCPICommand cmd = scpiInput;
    if (cmd.isQuery(1)) {
        QString spar = cmd.getParam(0);
        bool ok;
        double par = spar.toDouble(&ok);
        if (ok)
            return m_scpiQueryFormatter->m_gainScpiFormatter(getGainCorrectionTotal(par));
        return ZSCPI::scpiAnswer[ZSCPI::errval];
    }
    return ZSCPI::scpiAnswer[ZSCPI::nak];
}

QString AdjRangeScpi::scpiQueryGainCorrectionSingle(const QString &scpiInput)
{
    cSCPICommand cmd = scpiInput;
    if (cmd.isQuery(1)) {
        QString spar = cmd.getParam(0);
        bool ok;
        double par = spar.toDouble(&ok);
        if (ok)
            return m_scpiQueryFormatter->m_gainScpiFormatter(getGainCorrectionSingle(par));
        return ZSCPI::scpiAnswer[ZSCPI::errval];
    }
    return ZSCPI::scpiAnswer[ZSCPI::nak];
}

QString AdjRangeScpi::scpiQueryPhaseCorrectionTotal(const QString &scpiInput)
{
    cSCPICommand cmd = scpiInput;
    if (cmd.isQuery(1)) {
        QString spar = cmd.getParam(0);
        bool ok;
        double par = spar.toDouble(&ok);
        if (ok)
            return m_scpiQueryFormatter->m_phaseScpiFormatter(getPhaseCorrectionTotal(par));
        return ZSCPI::scpiAnswer[ZSCPI::errval];
    }
    return ZSCPI::scpiAnswer[ZSCPI::nak];
}

QString AdjRangeScpi::scpiQueryPhaseCorrectionSingle(const QString &scpiInput)
{
    cSCPICommand cmd = scpiInput;
    if (cmd.isQuery(1)) {
        QString spar = cmd.getParam(0);
        bool ok;
        double par = spar.toDouble(&ok);
        if (ok)
            return m_scpiQueryFormatter->m_phaseScpiFormatter(getPhaseCorrectionSingle(par));
        return ZSCPI::scpiAnswer[ZSCPI::errval];
    }
    return ZSCPI::scpiAnswer[ZSCPI::nak];
}

QString AdjRangeScpi::scpiQueryOffsetCorrectionTotal(const QString &scpiInput)
{
    cSCPICommand cmd = scpiInput;
    if (cmd.isQuery(1)) {
        QString spar = cmd.getParam(0);
        bool ok;
        double par = spar.toDouble(&ok);
        if (ok)
            return m_scpiQueryFormatter->m_offsetScpiFormatter(getOffsetCorrectionTotal(par));
        return ZSCPI::scpiAnswer[ZSCPI::errval];
    }
    return ZSCPI::scpiAnswer[ZSCPI::nak];
}

QString AdjRangeScpi::scpiQueryOffsetCorrectionSingle(const QString &scpiInput)
{
    cSCPICommand cmd = scpiInput;
    if (cmd.isQuery(1)) {
        QString spar = cmd.getParam(0);
        bool ok;
        double par = spar.toDouble(&ok);
        if (ok)
            return m_scpiQueryFormatter->m_offsetScpiFormatter(getOffsetCorrectionSingle(par));
        return ZSCPI::scpiAnswer[ZSCPI::errval];
    }
    return ZSCPI::scpiAnswer[ZSCPI::nak];
}

QString AdjRangeScpi::scpiQueryStatus(const QString &scpiInput)
{
    cSCPICommand cmd = scpiInput;
    if (cmd.isQuery())
        return QString("%1").arg(getAdjustmentStatus80Mask());
    return ZSCPI::scpiAnswer[ZSCPI::nak];
}

QString AdjRangeScpi::scpiCmdComputeJustData(const QString &scpiInput)
{
    cSCPICommand cmd = scpiInput;
    if (cmd.isCommand(1) && (cmd.getParam(0) == "")) {
        if (computeJustData())
            return ZSCPI::scpiAnswer[ZSCPI::ack];
        return ZSCPI::scpiAnswer[ZSCPI::erraut];
    }
    return ZSCPI::scpiAnswer[ZSCPI::nak];
}

QString AdjRangeScpi::scpiCmdInitJustData(const QString &scpiInput)
{
    cSCPICommand cmd = scpiInput;
    if (cmd.isCommand(1) && (cmd.getParam(0) == "")) {
        if (initJustData())
            return ZSCPI::scpiAnswer[ZSCPI::ack];
        return ZSCPI::scpiAnswer[ZSCPI::erraut];
    }
    return ZSCPI::scpiAnswer[ZSCPI::nak];
}

QString AdjRangeScpi::scpiQueryCvRatio(const QString &scpiInput)
{
    cSCPICommand cmd = scpiInput;
    if (cmd.isQuery(0))
        return QString::number(getClampCvRatio());
    return ZSCPI::scpiAnswer[ZSCPI::nak];
}

quint8 AdjRangeScpi::getAdjustmentStatus80Mask()
{
    return m_gainCorrection.getStatus() & m_phaseCorrection.getStatus() & m_offsetCorrection.getStatus();
}

bool AdjRangeScpi::initJustData()
{
    bool atLeastOneTouched = false;
    bool enable = false;
    if (m_permissions.funcAllowAdjGain(enable) && enable) {
        m_adjGroupData.initGain();
        atLeastOneTouched = true;
    }
    if (m_permissions.funcAllowAdjPhase(enable) && enable) {
        m_adjGroupData.initPhase();
        atLeastOneTouched = true;
    }
    if (m_permissions.funcAllowAdjOffset(enable) && enable) {
        m_adjGroupData.initOffset();
        atLeastOneTouched = true;
    }
    return atLeastOneTouched;
}

bool AdjRangeScpi::computeJustData()
{
    bool atLeastOneComputed = false;
    bool enable = false;
    AdjDataItem *gainItem = m_gainCorrection.getAdjItem();
    if (m_permissions.funcAllowAdjGain(enable) && enable) {
        gainItem->computeCoefficientsFromNodes();
        atLeastOneComputed = true;
    }
    AdjDataItem *phaseItem = m_phaseCorrection.getAdjItem();
    if (m_permissions.funcAllowAdjPhase(enable) && enable) {
        phaseItem->computeCoefficientsFromNodes();
        atLeastOneComputed = true;
    }
    AdjDataItem *offsetItem = m_offsetCorrection.getAdjItem();
    if (m_permissions.funcAllowAdjOffset(enable) && enable) {
        offsetItem->computeCoefficientsFromNodes();
        atLeastOneComputed = true;
    }
    return atLeastOneComputed;
}

double AdjRangeScpi::getGainCorrectionTotal(double par)
{
    return m_gainCorrection.getAdjItem()->getCorrection(par);
}

double AdjRangeScpi::getGainCorrectionSingle(double par)
{
    return m_gainCorrection.getAdjItem()->getCorrection(par);
}

double AdjRangeScpi::getPhaseCorrectionTotal(double par)
{
    return m_phaseCorrection.getAdjItem()->getCorrection(par);
}

double AdjRangeScpi::getPhaseCorrectionSingle(double par)
{
    return m_phaseCorrection.getAdjItem()->getCorrection(par);
}

double AdjRangeScpi::getOffsetCorrectionTotal(double par)
{
    return m_offsetCorrection.getAdjItem()->getCorrection(par);
}

double AdjRangeScpi::getOffsetCorrectionSingle(double par)
{
    return m_offsetCorrection.getAdjItem()->getCorrection(par);
}
