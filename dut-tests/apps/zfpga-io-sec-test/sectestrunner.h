#ifndef SECTESTRUNNER_H
#define SECTESTRUNNER_H

#include <secinterface.h>
#include <taskcontainerinterface.h>
#include <memory>

class SecTestRunner : public QObject
{
    Q_OBJECT
public:
    SecTestRunner(const QString &serverAddress, quint16 serverPort);
    void startTest(int iterations);
signals:
    void onTestFinished(bool ok, const QString &resultStr);

private slots:
    void onSequenceFinished(bool ok);
private:
    std::shared_ptr<Zera::cSECInterface> m_secInterface = std::make_shared<Zera::cSECInterface>();
    TaskContainerInterfacePtr m_taskSequence;
    std::shared_ptr<QString> m_resultStr = std::make_shared<QString>();
    const QString m_serverAddress;
    const quint16 m_serverPort;
};

#endif // SECTESTRUNNER_H
