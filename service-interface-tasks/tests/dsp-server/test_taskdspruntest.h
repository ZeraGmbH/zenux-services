#ifndef TEST_TASKDSPRUNTEST_H
#define TEST_TASKDSPRUNTEST_H

#include <QObject>

class test_taskdspruntest : public QObject
{
    Q_OBJECT
private slots:
    void checkScpiSend();
    void returnsResultOnSuccess();
    void failsOnErrorAnswer();
    void returnsResultOnSuccessForDataTest();
    void timeoutAndErrFunc();
};

#endif // TEST_TASKDSPRUNTEST_H