#ifndef DSPTESTRUNNER_H
#define DSPTESTRUNNER_H

#include <dspinterface.h>
#include <taskcontainerinterface.h>
#include <memory>

class DspTestRunner : public QObject
{
    Q_OBJECT
public:
    DspTestRunner(const QString &serverAddress, quint16 serverPort);
    void startTest(int testType, int iterations);
signals:
    void onTestFinished(bool ok, const QString &resultStr);

private slots:
    void onSequenceFinished(bool ok);
private:
    std::shared_ptr<Zera::cDSPInterface> m_dspInterface = std::make_shared<Zera::cDSPInterface>();
    TaskContainerInterfacePtr m_taskSequence;
    std::shared_ptr<QString> m_resultStr = std::make_shared<QString>();
    const QString m_serverAddress;
    const quint16 m_serverPort;
};

#endif // DSPTESTRUNNER_H