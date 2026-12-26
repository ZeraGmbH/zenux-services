#ifndef CLAMPRANGEFACTORY_H
#define CLAMPRANGEFACTORY_H

#include "senseinterfacecommon.h"
#include "clamprangeset.h"
#include <QList>
#include <memory>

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
