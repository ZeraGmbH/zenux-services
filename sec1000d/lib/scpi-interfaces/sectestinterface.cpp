#include "sectestinterface.h"
#include "secinterface.h"
#include "zscpi_response_definitions.h"

SecTestInterface::SecTestInterface(const std::shared_ptr<cSCPI> &scpiInterface, const QList<SecChannel*> &channels) :
    ScpiServerConnection(scpiInterface),
    m_secChannels(channels)
{
}

enum {
    scpiCmdFpgaRegIo
};

void SecTestInterface::initSCPIConnection()
{
    addDelegate("TEST", "FPGAREGIO", SCPI::isCmdwP, m_scpiInterface, scpiCmdFpgaRegIo);
}

void SecTestInterface::executeProtoScpi(int cmdCode, const ProtonetCommandPtr &protoCmd)
{
    cSCPICommand cmd = protoCmd->m_sInput;

    if (cmd.isCommand(1)) {
        switch (cmdCode)
        {
        case scpiCmdFpgaRegIo:
            protoCmd->m_sOutput = scpiRunTest(cmd);
            break;
        }
    }
    if (protoCmd->m_bwithOutput)
        emit cmdExecutionDone(protoCmd);
}

QString SecTestInterface::scpiRunTest(const cSCPICommand &cmd)
{
    if (cmd.isQuery())
        return ZSCPI::scpiAnswer[ZSCPI::nak];

    const QString scpiParam = cmd.getParam().replace(";", "");
    int iterationCount = scpiParam.toUInt();
    if (iterationCount == 0 || iterationCount > SecTestInterface::MaxIterations)
        return ZSCPI::scpiAnswer[ZSCPI::errval];

    return runTest(iterationCount);
}

static const QVector<quint32> &getTestPattern()
{
    static const QVector<quint32> testPattern {
        0x00000000,
        0xAAAAAAAA,
        0x99999999,
        0xFFFFFFFF,

        0x00000001,
        0x00000002,
        0x00000004,
        0x00000008,

        0x00000010,
        0x00000020,
        0x00000040,
        0x00000080,

        0x00000100,
        0x00000200,
        0x00000400,
        0x00000800,

        0x00001000,
        0x00002000,
        0x00004000,
        0x00008000,

        0x00010000,
        0x00020000,
        0x00040000,
        0x00080000,

        0x00100000,
        0x00200000,
        0x00400000,
        0x00800000,

        0x01000000,
        0x02000000,
        0x04000000,
        0x08000000,

        0x10000000,
        0x20000000,
        0x40000000,
        0x80000000,

        0xFFFFFFFF,
        0x99999999,
        0xAAAAAAAA,
        0x00000000
    };
    return testPattern;
}

QString SecTestInterface::runTest(int iterationCount)
{
    int channelCount = m_secChannels.count();

    // save initial
    QVector<quint32> foundValues(channelCount);
    for (int channel=0; channel<channelCount; ++channel)
        foundValues[channel] = m_secChannels[channel]->readRegister(ECALCREG::MTCNTin);

    int testPatternCount = getTestPattern().count();
    int errorCount = 0;
    for (int iteration=0; iteration<iterationCount; ++iteration) {
        for (int pattern=0; pattern<testPatternCount; ++pattern) {
            for (int channel=0; channel<channelCount; ++channel) {
                const int idx = (pattern + channel) % testPatternCount;
                const quint32 &patternValue = getTestPattern()[idx];
                m_secChannels[channel]->writeRegister(patternValue, ECALCREG::MTCNTin);
            }
            for (int channel=0; channel<channelCount; ++channel) {
                const int idx = (pattern + channel) % testPatternCount;
                const quint32 &patternValue = getTestPattern()[idx];
                const quint32 readValue = m_secChannels[channel]->readRegister(ECALCREG::MTCNTin);
                if (readValue != patternValue) {
                    qWarning("Error read on iteration: %i / channel %i / idx: %i / pattern: 0x%08X / read: 0x%08X", iteration, channel, idx, patternValue, readValue);
                    errorCount++;
                }
            }
        }
    }

    // restore initial
    for (int channel=0; channel<channelCount; ++channel)
        m_secChannels[channel]->writeRegister(foundValues[channel], ECALCREG::MTCNTin);

    QString testResult;
    int transationCount = iterationCount * testPatternCount * channelCount;
    if (errorCount == 0)
        testResult = QString("OK: %1 transactions").arg(transationCount);
    else
        testResult = QString("ERROR: %1 transactions / %2 errors").arg(transationCount).arg(errorCount);
    return testResult;
}
