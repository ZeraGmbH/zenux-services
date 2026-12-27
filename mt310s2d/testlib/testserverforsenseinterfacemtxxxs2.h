#ifndef TESTSERVERFORSENSEINTERFACEMTXXXS2_H
#define TESTSERVERFORSENSEINTERFACEMTXXXS2_H

#include "testpcbserver.h"
#include "senseinterfacecommon.h"
#include "mt310s2systeminterface.h"
#include "clampinterface.h"
#include "generatorinterface.h"
#include "samplinginterface.h"
#include "abstractfactoryi2cctrl.h"

class TestServerForSenseInterfaceMtxxxs2 : public TestPcbServer
{
public:
    TestServerForSenseInterfaceMtxxxs2(const AbstractFactoryI2cCtrlPtr &ctrlFactory,
                                       const VeinTcp::AbstractTcpNetworkFactoryPtr &tcpNetworkFactory,
                                       const QString &serviceNameForAlternateDevice = "mt310s2",
                                       bool systemInfoMock = false);
    ~TestServerForSenseInterfaceMtxxxs2() override;
    QString getDeviceVersion() { return m_systemInfo->getDeviceVersion(); }

    SenseInterfaceCommon *getSenseInterface() { return m_senseInterface.get(); }
    cClampInterface *getClampInterface() { return m_clampInterface.get(); }
    GeneratorInterface* getGeneratorInterface() { return m_generatorInterface.get(); }
    Mt310s2SystemInfo *getSystemInfo() { return m_systemInfo.get(); }

    static double calcAdjValue(double value, double coeff0, double coeff1, double coeff2);
    static double calcGainValue(double value);
    static double calcPhaseValue(double value);
    static double calcOffsetValue(double value);
    static double getCvRatioC200A();
    static double calcGainValueClamp(double value);
    static double calcPhaseValueClamp(double value);
    static double calcOffsetValueClamp(double value);

    cClamp *addClamp(int clampType, const QString &channelAlias);
    void addStdClamp();
    cClamp *setOneClamp(int clampType, const QString &channelAlias);
    void removeAllClamps();

    void setSourceOnMode(const QStringList &channelMNamesOn);

private:
    std::unique_ptr<Mt310s2SystemInfo> m_systemInfo;
    std::unique_ptr<SenseInterfaceCommon> m_senseInterface;
    std::unique_ptr<cClampInterface> m_clampInterface;
    std::unique_ptr<GeneratorInterface> m_generatorInterface;
    std::unique_ptr<Mt310s2SystemInterface> m_systemInterface;
    std::unique_ptr<cSamplingInterface> m_samplingInterface;
    SourceControlSettings* m_sourceControlSettings = nullptr;
};

#endif // TESTSERVERFORSENSEINTERFACEMTXXXS2_H
