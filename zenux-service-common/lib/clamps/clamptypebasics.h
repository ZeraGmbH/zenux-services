#ifndef CLAMPTYPEBASICS_H
#define CLAMPTYPEBASICS_H

#include "adjustmenteepromreadwrite.h"

class ClampTypeBasics
{
public:
    enum ClampTypes // APPEND NEW TYPES AT BOTTOM
    {
        undefined,
        CL120A,
        CL300A,
        CL1000A,
        EMOB32,
        EMOB200DC,
        EMOB80,
        RC3000,
        CL200ADC1000VDC, // LEM
        CL1000VDC,

        CL8ADC1000VDC,  // TESLA
        CL800ADC1000VDC,

        EMOB500DC,

        CL8ADC1400VDC,  // VDE
        CL800ADC1400VDC,
        CL1400VDC,

        CL1200ADC1400VDC, // LEM-3

        EMOB750DC,
        EMOB500_01DC, // EMOB 750 as EMOB 500

        anzCL
    };

    static ClampTypes readClampType(AdjustmentEepromReadWrite &eepromReadWrite);
    static bool isValidClampType(quint8 type);
    static bool isClampOnly(quint8 type); // if not sure: false
    static QString getClampTypeName(quint8 type);

    static int rangeFlagsExtern();
    static int rangeFlagsExternDc(); // maybe this can go - for now just compatibility
};

#endif // CLAMPTYPEBASICS_H
