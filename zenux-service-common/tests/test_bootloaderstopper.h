#ifndef TEST_BOOTLOADERSTOPPER_H
#define TEST_BOOTLOADERSTOPPER_H

#include <QObject>

class test_bootloaderstopper : public QObject
{
    Q_OBJECT
private slots:
    void init();
    void applicationRunning();
    void bootloaderRunning();
};

#endif // TEST_BOOTLOADERSTOPPER_H
