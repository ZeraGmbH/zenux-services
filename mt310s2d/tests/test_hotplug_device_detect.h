#ifndef TEST_HOTPLUG_DEVICE_DETECT_H
#define TEST_HOTPLUG_DEVICE_DETECT_H

#include "testhotplugctrlfactoryi2cctrl.h"
#include "testi2csettings.h"
#include "sensesettings.h"
#include "mockmt310s2d.h"
#include <resmanrunfacade.h>

class test_hotplug_device_detect : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase();
    void initTestCase_data();
    void init();
    void cleanup();

    void noDevices();
    void clampI1();
    void clampI1I2();
    void emobI3IAux();
    void clampI1I2EmobI3IAux();

private:
    void createServers();

    Zera::XMLConfig::cReader m_configReader;
    std::shared_ptr<TestI2cSettings> m_i2cSettings;
    cSenseSettingsPtr m_senseSettings;

    TestHotPlugCtrlFactoryI2cCtrlPtr m_ctrlFactory;
    VeinTcp::AbstractTcpNetworkFactoryPtr m_tcpNetworkFactory;
    std::unique_ptr<ResmanRunFacade> m_resman;
    std::unique_ptr<MockMt310s2d> m_mt310s2d;
};

#endif // TEST_HOTPLUG_DEVICE_DETECT_H
