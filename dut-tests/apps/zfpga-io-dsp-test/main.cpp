#include "dsptestrunner.h"
#include <QCoreApplication>
#include <QCommandLineParser>

// server side constraint from ZDspServer::runDspTest - the test count must be at most 1000
static constexpr int MaxIterations = 1000;

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    // command line parameters
    QCommandLineParser cmdLineParser;
    cmdLineParser.setApplicationDescription("zfpga-io-dsp-test - runs DSP SCPI command SYSTEM:DSP:TEST");
    cmdLineParser.addHelpOption();

    QCommandLineOption serverAddressOption({"a", "address"}, "DSP server address", "address", "127.0.0.1");
    cmdLineParser.addOption(serverAddressOption);

    QCommandLineOption serverPortOption({"p", "port"}, "DSP server protobuf port", "port", "6310");
    cmdLineParser.addOption(serverPortOption);

    QString iterationsDescription = QString("Number of iterations [1;%1]").arg(MaxIterations);
    QCommandLineOption iterationCount({"i", "iterations"}, iterationsDescription, "iterations", "100");
    cmdLineParser.addOption(iterationCount);

    QString testTypeDescription = QString("Test type [0,1] - 0: boot test, 1: data write/read test");
    QCommandLineOption testType({"t", "type"}, testTypeDescription, "type", "0");
    cmdLineParser.addOption(testType);

    cmdLineParser.process(app);
    const QString serverAddress = cmdLineParser.value(serverAddressOption);
    bool portOk = false;
    const int serverPort = cmdLineParser.value(serverPortOption).toInt(&portOk);
    int iterations = cmdLineParser.value(iterationCount).toInt();
    bool typeOk = false;
    const int dspTestType = cmdLineParser.value(testType).toInt(&typeOk);
    if (!portOk || serverPort <= 0 || serverPort > 65535 ||
       iterations <= 0 || iterations > MaxIterations ||
       !typeOk || dspTestType < 0 || dspTestType > 1)
        cmdLineParser.showHelp(-1);

    // perform I/O test
    DspTestRunner testRunner(serverAddress, static_cast<quint16>(serverPort));

    int exitCode = -1;
    QObject::connect(&testRunner, &DspTestRunner::onTestFinished, &app,
                     [&](bool ok, const QString &resultStr) {
        if (ok) {
            qInfo("%s", qPrintable(resultStr));
            exitCode = 0;
        }
        else {
            const QString errorStr = resultStr.isEmpty()
                    ? QString("SYSTEM:DSP:TEST failed - no server answer received")
                    : resultStr;
            qCritical("%s", qPrintable(errorStr));
        }
        app.exit();
    });

    testRunner.startTest(dspTestType, iterations);

    app.exec();
    return exitCode;
}