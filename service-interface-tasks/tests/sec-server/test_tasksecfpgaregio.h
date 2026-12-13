#ifndef TEST_TASKSECFPGAREGIO_H
#define TEST_TASKSECFPGAREGIO_H

#include <QObject>

class test_tasksecfpgaregio : public QObject
{
    Q_OBJECT
private slots:
    void checkScpiSend();
    void returnsResultOnSuccess();
    void failsOnErrorAnswer();
    void timeoutAndErrFunc();
};

#endif // TEST_TASKSECFPGAREGIO_H
