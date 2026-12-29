#ifndef TEST_CLAMP_BASICS_H
#define TEST_CLAMP_BASICS_H

#include <QObject>

class test_clamp_basics : public QObject
{
    Q_OBJECT
private slots:
    void clampOnlyTypeDetection();
};

#endif // TEST_CLAMP_BASICS_H
