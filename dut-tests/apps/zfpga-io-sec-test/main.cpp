#include "sectestrunner.h"
#include <sectestinterface.h>
#include <QCoreApplication>
#include <QCommandLineParser>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    // command line parameters
    QCommandLineParser cmdLineParser;
    cmdLineParser.setApplicationDescription("zfpga-io-sec-test - runs SEC SCPI command TEST:FPGAREGIO");
    cmdLineParser.addHelpOption();

    QCommandLineOption serverAddressOption({"a", "address"}, "SEC server address", "address", "127.0.0.1");
    cmdLineParser.addOption(serverAddressOption);

    QCommandLineOption serverPortOption({"p", "port"}, "SEC server protobuf port", "port", "6305");
    cmdLineParser.addOption(serverPortOption);

    QString iterationsDescription = QString("Number of iterations [1;%1]").arg(SecTestInterface::MaxIterations);
    QCommandLineOption iterationCount({"i", "iterations"}, iterationsDescription, "iterations", "100");
    cmdLineParser.addOption(iterationCount);

    cmdLineParser.process(app);
    const QString serverAddress = cmdLineParser.value(serverAddressOption);
    bool portOk = false;
    const int serverPort = cmdLineParser.value(serverPortOption).toInt(&portOk);
    int iterations = cmdLineParser.value(iterationCount).toInt();
    if (!portOk || serverPort <= 0 || serverPort > 65535 ||
       iterations <= 0 || iterations > SecTestInterface::MaxIterations)
        cmdLineParser.showHelp(-1);

    // perform I/O test
    SecTestRunner testRunner(serverAddress, static_cast<quint16>(serverPort));

    int exitCode = -1;
    QObject::connect(&testRunner, &SecTestRunner::onTestFinished, &app,
                     [&](bool ok, const QString &resultStr) {
        if (ok) {
            qInfo("%s", qPrintable(resultStr));
            exitCode = 0;
        }
        else {
            const QString errorStr = resultStr.isEmpty()
                    ? QString("TEST:FPGAREGIO failed - no server answer received")
                    : resultStr;
            qCritical("%s", qPrintable(errorStr));
        }
        app.exit();
    });

    testRunner.startTest(iterations);

    app.exec();
    return exitCode;
}
