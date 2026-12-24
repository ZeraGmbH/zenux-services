#ifndef CLAMPRANGEFACTORY_H
#define CLAMPRANGEFACTORY_H

#include "senseinterfacecommon.h"
#include <QList>
#include <memory>

// Caller owns the ranges in the returned set!
struct ClampRangeSet
{
    QList<SenseRangeCommon *> m_rangeList;          // primary (current) channel
    QList<SenseRangeCommon *> m_rangeListSecondary; // paired voltage channel, if any
    QString m_channelNameSecondary;                 // empty for clamps without a secondary channel
};

class ClampRangeFactory
{
public:
    static ClampRangeSet createRanges(quint8 type,
                                      const std::shared_ptr<cSCPI> &scpiInterface,
                                      SenseInterfaceCommon *senseInterface,
                                      const QString &channelName,
                                      quint8 ctrlChannelSecondary);
};

#endif // CLAMPRANGEFACTORY_H
