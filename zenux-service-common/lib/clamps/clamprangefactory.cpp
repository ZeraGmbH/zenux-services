#include "clamprangefactory.h"
#include "clamptypebasics.h"
#include "adjrangescpiclamp.h"
#include "clampsenserange.h"
#include "permissionfunctions.h"

static ClampSenseRange *createRange(const std::shared_ptr<cSCPI> &scpiInterface,
                                    SenseInterfaceCommon *senseInterface,
                                    const QString &channelName,
                                    const QString &internalVoltageRangeName,
                                    double cvRatio,
                                    const QString &clampRangeName,
                                    double nominalValue,
                                    double rejection,
                                    double ovRejection,
                                    quint8 selCode,
                                    quint16 flags,
                                    const PermissionStructAdj &permissions = PermissionStructAdj())
{
    AdjRangeScpiClamp *justData = new AdjRangeScpiClamp(scpiInterface,
                                                        senseInterface->getRange(channelName, internalVoltageRangeName),
                                                        cvRatio,
                                                        permissions);
    return new ClampSenseRange(scpiInterface,
                               clampRangeName,
                               nominalValue,
                               rejection, ovRejection,
                               selCode,
                               flags,
                               justData);
}

static void addSecondaryRange(ClampRangeSet &rangeSet,
                              const std::shared_ptr<cSCPI> &scpiInterface,
                              SenseInterfaceCommon *senseInterface,
                              const QString &internalVoltageRangeName,
                              quint8 selCode,
                              quint8 ctrlChannelSecondary,
                              const QString &clampRangeName,
                              double nominalValue,
                              double rejection,
                              double ovRejection,
                              double cvRatio,
                              const PermissionStructAdj &permissions = PermissionStructAdj())
{
    rangeSet.m_channelNameSecondary = senseInterface->getChannelByCtrlChannelNo(ctrlChannelSecondary);
    rangeSet.m_rangeListSecondary.append(createRange(scpiInterface, senseInterface, rangeSet.m_channelNameSecondary,
             internalVoltageRangeName, cvRatio, clampRangeName, nominalValue, rejection, ovRejection, selCode,
             ClampTypeBasics::rangeFlagsExternDc(), permissions));
}

static void createLEM1000VRanges(ClampRangeSet &rangeSet,
                                 const std::shared_ptr<cSCPI> &scpiInterface,
                                 SenseInterfaceCommon *senseInterface,
                                 quint8 ctrlChannelSecondary,
                                 const PermissionStructAdj &permissions)
{
    addSecondaryRange(rangeSet, scpiInterface, senseInterface, "8V", 1/*8V*/, ctrlChannelSecondary,
                      "C1000V", 1000.0, 3535110.0, 3535110.0 * 1.25, 118.6, permissions);
}

static void createVDE1400VRanges(ClampRangeSet &rangeSet,
                                 const std::shared_ptr<cSCPI> &scpiInterface,
                                 SenseInterfaceCommon *senseInterface,
                                 quint8 ctrlChannelSecondary,
                                 const PermissionStructAdj &permissions)
{
    addSecondaryRange(rangeSet, scpiInterface, senseInterface, "8V", 1/*8V*/, ctrlChannelSecondary,
                      "C1400V", 1400.0, 3966009.0, 3966009.0 * 1.25, 148.1, permissions);
}

ClampRangeSet ClampRangeFactory::createRanges(quint8 type,
                                              const std::shared_ptr<cSCPI> &scpiInterface,
                                              SenseInterfaceCommon *senseInterface,
                                              const QString &channelName,
                                              quint8 ctrlChannelSecondary)
{
    ClampRangeSet rangeSet;
    PermissionStructAdj permissionsOffsetAllowedAlways;
    permissionsOffsetAllowedAlways.funcAllowAdjOffset = PermissionFunctions::allowAlways;
    const quint16 acClampFlags = ClampTypeBasics::rangeFlagsExtern();
    const quint16 dcClampMask = ClampTypeBasics::rangeFlagsExternDc();
    switch (type)
    {
    case ClampTypeBasics::CL120A:
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("2V"), 48.0, "C100A", 100.0, 2953735.0, 3692169.0, 11, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("1V"), 48.0, "C50A", 50.0, 2953735.0, 3692169.0, 12, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("200mV"), 48.0, "C10A", 10.0, 2796203.0, 3495254.0, 14, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("100mV"), 48.0, "C5A", 5.0, 3495253.0, 4369066.0, 15, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("20mV"), 48.0, "C1A", 1.0, 2796203.0, 3495254.0, 17, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("10mV"), 48.0, "C500mA", 0.5, 3495253.0, 4369066.0, 18, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("2mV"), 48.0, "C100mA", 0.1, 2796203.0, 3495254.0, 20, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("2mV"), 48.0, "C50mA", 0.05, 1398101.0, 1747626.0, 20, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("2mV"), 48.0, "C10mA", 0.01, 279620.0, 349525.0, 20, acClampFlags));
        break;

    case ClampTypeBasics::CL300A:
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("5V"), 120.0, "C300A", 300.0, 2097152.0, 2097152.0, 10, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("2V"), 120.0, "C150A", 150.0, 1772241.0, 2215302.0, 11, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("500mV"), 120.0, "C30A", 30.0, 1772241.0, 2215302.0, 13, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("200mV"), 120.0, "C15A", 15.0, 1677722.0, 2097153.0, 14, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("50mV"), 120.0, "C3A", 3.0, 1677722.0, 2097153.0, 16, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("20mV"), 120.0, "C1.5A", 1.5, 1677722.0, 2097153.0, 17, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("5mV"), 120.0, "C300mA", 0.3, 1677722.0, 2097153.0, 19, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("2mV"), 120.0, "C150mA", 0.15, 1677722.0, 2097153.0, 20, acClampFlags));
        break;

    case ClampTypeBasics::CL1000A:
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("1V"), 1200.0, "C1000A", 1000.0, 2362988.0, 2362988.0, 12, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("500mV"), 1200.0, "C300A", 300.0, 1772241.0, 2215302.0, 13, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("100mV"), 1200.0, "C100A", 100.0, 2796203.0, 3495254.0, 15, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("50mV"), 1200.0, "C30A", 30.0, 1677722.0, 2097153.0, 16, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("10mV"), 1200.0, "C10A", 10.0, 2796203.0, 3495254.0, 18, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("5mV"), 1200.0, "C3A", 3.0, 1677722.0, 2097153.0, 19, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("2mV"), 1200.0, "C1A", 1.0, 1118481.0, 1398109.0, 20, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("2mV"), 1200.0, "C300mA", 0.3, 335544.0, 419430.0, 20, acClampFlags));
        break;

    case ClampTypeBasics::EMOB32:
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("2V"), 1000.0, "C50A", 50.0, 1772241.0, 2215301.0, 11, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("500mV"), 1000.0, "C10A", 10.0, 1772241.0, 2215301.0, 13, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("200mV"), 1000.0, "C5A", 5.0, 1677722.0, 2097152.0, 14, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("50mV"), 1000.0, "C1A", 1.0, 1677722.0, 2097152.0, 16, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("20mV"), 1000.0, "C500mA", 0.5, 1677722.0, 2097152.0, 17, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("5mV"), 1000.0, "C100mA", 0.1, 1677722.0, 2097152.0, 19, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("2mV"), 1000.0, "C50mA", 0.05, 1677722.0, 2097152.0, 20, acClampFlags));
        break;

    case ClampTypeBasics::EMOB200DC:
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("5V"), 1000.0, "C200A", 200.0, 2516582.0, 2516582.0 * 1.25, 0x0A, dcClampMask));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("500mV"), 1000.0, "C20A", 20.0, 2126689.0, 2126689.0 * 1.25, 0x0D, dcClampMask));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("50mV"), 1000.0, "C2A", 2.0, 2013266.0, 2013266.0 * 1.25, 0x10, dcClampMask));
        addSecondaryRange(rangeSet, scpiInterface, senseInterface, "8V", 1/*8V*/, ctrlChannelSecondary, "C1000V", 1000.0, 3466367.0, 3466367.0 * 1.25, 121.0);
        break;

    case ClampTypeBasics::EMOB80:
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("5V"), 1000.0, "C100A", 100.0, 2097152.0, 2621440.0, 10, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("2V"), 1000.0, "C50A", 50.0, 1772241.0, 2215301.0, 11, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("500mV"), 1000.0, "C10A", 10.0, 1772241.0, 2215301.0, 13, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("200mV"), 1000.0, "C5A", 5.0, 1677722.0, 2097152.0, 14, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("50mV"), 1000.0, "C1A", 1.0, 1677722.0, 2097152.0, 16, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("20mV"), 1000.0, "C500mA", 0.5, 1677722.0, 2097152.0, 17, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("5mV"), 1000.0, "C100mA", 0.1, 1677722.0, 2097152.0, 19, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("2mV"), 1000.0, "C50mA", 0.05, 1677722.0, 2097152.0, 20, acClampFlags));
        break;

    case ClampTypeBasics::RC3000:
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("5V"), 1000.0, "C3000A", 3000.0, 2516582.0, 2516582.0, 10, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("500mV"), 1000.0, "C300A", 300.0, 2126689.0, 2126689.0 * 1.25, 13, acClampFlags));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("50mV"), 1000.0, "C30A", 30.0, 2013266.0, 2013266.0 * 1.25, 16, acClampFlags));
        break;

    case ClampTypeBasics::CL200ADC1000VDC:
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("8V"), 500.0, "C200A", 200.0, 2516582.0, 2516582.0 * 1.25, 0x09, dcClampMask, permissionsOffsetAllowedAlways));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("5V"), 500.0, "C100A", 100.0, 2516582.0, 2516582.0 * 1.25, 0x0A, dcClampMask, permissionsOffsetAllowedAlways));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("2V"), 500.0, "C50A", 50.0, 2126689.0, 2126689.0 * 1.25, 0x0B, dcClampMask, permissionsOffsetAllowedAlways));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("1V"), 500.0, "C20A", 20.0, 1701351.0, 1701351.0 * 1.25, 0x0C, dcClampMask, permissionsOffsetAllowedAlways));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("500mV"), 500.0, "C10A", 10.0, 2126689.0, 2126689.0 * 1.25, 0x0D, dcClampMask, permissionsOffsetAllowedAlways));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("200mV"), 500.0, "C5A", 5.0, 2013266.0, 2013266.0 * 1.25, 0x0E, dcClampMask, permissionsOffsetAllowedAlways));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("100mV"), 500.0, "C2A", 2.0, 2013266.0, 2013266.0 * 1.25, 0x0F, dcClampMask, permissionsOffsetAllowedAlways));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("50mV"), 500.0, "C1A", 1.0, 2013266.0, 2013266.0 * 1.25, 0x10, dcClampMask, permissionsOffsetAllowedAlways));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("20mV"), 500.0, "C500mA", 0.5, 2013266.0, 2013266.0 * 1.25, 0x11, dcClampMask, permissionsOffsetAllowedAlways));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("10mV"), 500.0, "C200mA", 0.2, 2013266.0, 2013266.0 * 1.25, 0x12, dcClampMask, permissionsOffsetAllowedAlways));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("5mV"), 500.0, "C100mA", 0.1, 2013266.0, 2013266.0 * 1.25, 0x13, dcClampMask, permissionsOffsetAllowedAlways));
        createLEM1000VRanges(rangeSet, scpiInterface, senseInterface, ctrlChannelSecondary, permissionsOffsetAllowedAlways);
        break;

    case ClampTypeBasics::CL1000VDC:
        createLEM1000VRanges(rangeSet, scpiInterface, senseInterface, ctrlChannelSecondary, permissionsOffsetAllowedAlways);
        break;

    case ClampTypeBasics::CL8ADC1000VDC:
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("1V"), 30.0, "C8A", 8.0, 3024625.0, 3024625.0 * 1.25, 0x0C, dcClampMask, permissionsOffsetAllowedAlways));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("500mV"), 30.0, "C4A", 4.0, 3780781.0, 3780781.0 * 1.25, 0x0D, dcClampMask, permissionsOffsetAllowedAlways));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("200mV"), 30.0, "C2A", 2.0, 3579139.0, 3579139.0 * 1.25, 0x0E, dcClampMask, permissionsOffsetAllowedAlways));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("100mV"), 30.0, "C800mA", 0.8, 3579139.0, 3579139.0 * 1.25, 0x0F, dcClampMask, permissionsOffsetAllowedAlways));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("50mV"), 30.0, "C400mA", 0.4, 3579139.0, 3579139.0 * 1.25, 0x10, dcClampMask, permissionsOffsetAllowedAlways));
        createLEM1000VRanges(rangeSet, scpiInterface, senseInterface, ctrlChannelSecondary, permissionsOffsetAllowedAlways);
        break;

    case ClampTypeBasics::CL800ADC1000VDC:
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("2V"), 1500.0, "C800A", 800.0, 3024625.0, 3024625.0 * 1.30, 0x0B, dcClampMask, permissionsOffsetAllowedAlways));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("1V"), 1500.0, "C400A", 400.0, 3024625.0, 3024625.0 * 1.25, 0x0C, dcClampMask, permissionsOffsetAllowedAlways));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("500mV"), 1500.0, "C200A", 200.0, 3780781.0, 3780781.0 * 1.25, 0x0D, dcClampMask, permissionsOffsetAllowedAlways));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("200mV"), 1500.0, "C80A", 80.0, 2863312.0, 2863312.0 * 1.25, 0x0E, dcClampMask, permissionsOffsetAllowedAlways));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("100mV"), 1500.0, "C40A", 40.0, 3579139.0, 3579139.0 * 1.25, 0x0F, dcClampMask, permissionsOffsetAllowedAlways));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("50mV"), 1500.0, "C20A", 20.0, 3579139.0, 3579139.0 * 1.25, 0x10, dcClampMask, permissionsOffsetAllowedAlways));
        createLEM1000VRanges(rangeSet, scpiInterface, senseInterface, ctrlChannelSecondary, permissionsOffsetAllowedAlways);
        break;

    case ClampTypeBasics::EMOB500DC:
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("5V"), 2000.0, "C500A", 500.0, 3145728.0, 3145728.0 * 1.25, 0x0A, dcClampMask));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("500mV"), 2000.0, "C50A", 50.0, 2658362.0, 2658362.0 * 1.25, 0x0D, dcClampMask));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("50mV"), 2000.0, "C5A", 5.0, 2516582.0, 2516582.0 * 1.25, 0x10, dcClampMask));
        addSecondaryRange(rangeSet, scpiInterface, senseInterface, "8V", 1/*8V*/, ctrlChannelSecondary, "C1000V", 1000.0, 3466367.0, 3466367.0 * 1.25, 121.0);
        break;

    case ClampTypeBasics::EMOB750DC:
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("2V"), 1500.0, "C750A", 750.0, 5316723.0, 5316723.0 *1.066, 0x0B, dcClampMask));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("200mV"), 1500.0, "C75A", 75.0, 5033165.0, 5033165.0 * 1.25, 0x0E, dcClampMask));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("20mV"), 1500.0, "C7.5A", 7.50, 5033165.0, 5033165.0 * 1.25, 0x11, dcClampMask));
        addSecondaryRange(rangeSet, scpiInterface, senseInterface, "8V", 1/*8V*/, ctrlChannelSecondary, "C1000V", 1000.0, 3466367.0, 3466367.0 * 1.25, 121.0);
        break;

    case ClampTypeBasics::EMOB500_01DC:
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("2V"), 1500.0, "C500A", 500.0, 3544482.0, 3544482.0 * 1.25, 0x0B, dcClampMask));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("200mV"), 1500.0, "C50A", 50.0, 3355443.0, 3355443.0 * 1.25, 0x0E, dcClampMask));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("20mV"), 1500.0, "C5A", 5.0, 3355443.0, 3355443.0 * 1.25, 0x11, dcClampMask));
        addSecondaryRange(rangeSet, scpiInterface, senseInterface, "8V", 1/*8V*/, ctrlChannelSecondary, "C1000V", 1000.0, 3466367.0, 3466367.0 * 1.25, 121.0);
        break;

    case ClampTypeBasics::CL8ADC1400VDC:
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("1V"), 30.0, "C8A", 8.0, 3024625.0, 3024625.0 * 1.25, 0x0C, dcClampMask, permissionsOffsetAllowedAlways));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("500mV"), 30.0, "C4A", 4.0, 3780781.0, 3780781.0 * 1.25, 0x0D, dcClampMask, permissionsOffsetAllowedAlways));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("200mV"), 30.0, "C2A", 2.0, 3579139.0, 3579139.0 * 1.25, 0x0E, dcClampMask, permissionsOffsetAllowedAlways));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("100mV"), 30.0, "C800mA", 0.8, 3579139.0, 3579139.0 * 1.25, 0x0F, dcClampMask, permissionsOffsetAllowedAlways));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("50mV"), 30.0, "C400mA", 0.4, 3579139.0, 3579139.0 * 1.25, 0x10, dcClampMask, permissionsOffsetAllowedAlways));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("20mV"), 30.0, "C200mA", 0.2, 3579139.0, 3579139.0 * 1.25, 0x11, dcClampMask, permissionsOffsetAllowedAlways));
        createVDE1400VRanges(rangeSet, scpiInterface, senseInterface, ctrlChannelSecondary, permissionsOffsetAllowedAlways);
        break;

    case ClampTypeBasics::CL800ADC1400VDC:
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("2V"), 1500.0, "C800A", 800.0, 3024625.0, 3024625.0 * 1.30, 0x0B, dcClampMask));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("1V"), 1500.0, "C400A", 400.0, 3024625.0, 3024625.0 * 1.25, 0x0C, dcClampMask));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("500mV"), 1500.0, "C200A", 200.0, 3780781.0, 3780781.0 * 1.25, 0x0D, dcClampMask));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("200mV"), 1500.0, "C80A", 80.0, 2863312.0, 2863312.0 * 1.25, 0x0E, dcClampMask));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("100mV"), 1500.0, "C40A", 40.0, 3579139.0, 3579139.0 * 1.25, 0x0F, dcClampMask));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("50mV"), 1500.0, "C20A", 20.0, 3579139.0, 3579139.0 * 1.25, 0x10, dcClampMask));
        createVDE1400VRanges(rangeSet, scpiInterface, senseInterface, ctrlChannelSecondary, permissionsOffsetAllowedAlways);
        break;

    case ClampTypeBasics::CL1200ADC1400VDC:
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("5V"), 1500.0, "C1200A", 1200.0, 2684355.0, 2684355.0 * 1.2625, 0x0A, dcClampMask, permissionsOffsetAllowedAlways));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("2V"), 1500.0, "C800A", 800.0, 3024625.0, 3024625.0 * 1.30, 0x0B, dcClampMask, permissionsOffsetAllowedAlways));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("1V"), 1500.0, "C400A", 400.0, 3024625.0, 3024625.0 * 1.25, 0x0C, dcClampMask, permissionsOffsetAllowedAlways));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("500mV"), 1500.0, "C200A", 200.0, 3780781.0, 3780781.0 * 1.25, 0x0D, dcClampMask, permissionsOffsetAllowedAlways));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("200mV"), 1500.0, "C80A", 80.0, 2863312.0, 2863312.0 * 1.25, 0x0E, dcClampMask, permissionsOffsetAllowedAlways));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("100mV"), 1500.0, "C40A", 40.0, 3579139.0, 3579139.0 * 1.25, 0x0F, dcClampMask, permissionsOffsetAllowedAlways));
        rangeSet.m_rangeList.append(createRange(scpiInterface, senseInterface, channelName, QString("50mV"), 1500.0, "C20A", 20.0, 3579139.0, 3579139.0 * 1.25, 0x10, dcClampMask, permissionsOffsetAllowedAlways));
        createVDE1400VRanges(rangeSet, scpiInterface, senseInterface, ctrlChannelSecondary, permissionsOffsetAllowedAlways);
        break;

    case ClampTypeBasics::CL1400VDC:
        createVDE1400VRanges(rangeSet, scpiInterface, senseInterface, ctrlChannelSecondary, permissionsOffsetAllowedAlways);
        break;

    }
    return rangeSet;
}
