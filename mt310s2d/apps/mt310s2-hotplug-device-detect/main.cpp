#include "mtxxxs2hotplugdevicedetect.h"
#include <QCoreApplication>
#include <QCommandLineParser>
#include <QFile>

// A shell script helper for multiple firmware update
// It creates the file /tmp/hotplug-i2c-mux-info containing space separated
// PCA9547 muxer values for devices detected e.g for IL1,IL2,IL3,IAUX
// 0x09 0x0A 0x0B 0x0C

// Quick-hack-lazy:
static constexpr bool TESTMODE = false;

int main( int argc, char *argv[] )
{
    QCoreApplication app(argc, argv);
    QCommandLineParser parser;
    const QCommandLineOption deviceparam("d", "device", "Device name");
    parser.addOption(deviceparam);
    parser.process(app);
    QString serviceName = "mt310s2d";
    if (parser.isSet(deviceparam)) {
        QString deviceName = parser.value(deviceparam);
        if (!MTxxxs2HotplugDeviceDetect::isDeviceSupported(deviceName))
            return -1;
        serviceName = deviceName + "d";
    }

    QStringList muxerStrings = MTxxxs2HotplugDeviceDetect::getI2cMuxerValues(serviceName, TESTMODE);
    QFile file("/tmp/hotplug-i2c-mux-info");
    if (file.open(QFile::WriteOnly)) {
        file.write(muxerStrings.join(" ").toLocal8Bit());
        file.close();
    }
    return 0;
}
