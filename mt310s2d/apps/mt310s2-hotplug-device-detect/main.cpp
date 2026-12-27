#include "mtxxxs2hotplugdevicedetect.h"
#include <QFile>

// A shell script helper for multiple firmware update
// It creates the file /tmp/hotplug-i2c-mux-info containing space separated
// PCA9547 muxer values for devices detected e.g for IL1,IL2,IL3,IAUX
// 0x09 0x0A 0x0B 0x0C

int main( int argc, char *argv[] )
{
    QStringList muxerStrings = MTxxxs2HotplugDeviceDetect::getI2cMuxerValues();
    QFile file("/tmp/hotplug-i2c-mux-info");
    if (file.open(QFile::WriteOnly)) {
        file.write(muxerStrings.join(" ").toLocal8Bit());
        file.close();
    }
    return 0;
}
