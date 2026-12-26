#ifndef CLAMPRANGESET_H
#define CLAMPRANGESET_H

#include "senserangecommon.h"

struct ClampRangeSet
{
    QList<SenseRangeCommon *> m_rangeList;          // primary (current) channel
    QList<SenseRangeCommon *> m_rangeListSecondary; // paired voltage channel, if any
    QString m_channelNameSecondary;                 // empty for clamps without a secondary channel
};

#endif // CLAMPRANGESET_H
