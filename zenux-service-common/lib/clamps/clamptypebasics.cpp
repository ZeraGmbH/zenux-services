#include "clamptypebasics.h"
#include "senseinterfacecommon.h"
#include <QDataStream>

ClampTypeBasics::ClampTypes ClampTypeBasics::readClampType(AdjustmentEepromReadWrite &eepromReadWrite)
{
    if (eepromReadWrite.readData()) {
        QByteArray ba = eepromReadWrite.getData();
        quint8 type;
        QDataStream stream(&ba, QIODevice::ReadWrite);
        stream.setVersion(QDataStream::Qt_5_4);
        stream.skipRawData(6);
        stream >> type;
        return ClampTypes(type);
    }
    return undefined;
}

bool ClampTypeBasics::isValidClampType(quint8 type)
{
    return type > undefined && type < anzCL;
}

bool ClampTypeBasics::isClampOnly(quint8 type)
{
    if (!isValidClampType(type))
        return false;
    QString typeName = getClampTypeName(type);
    return typeName.startsWith("CL") || typeName.startsWith("RC");
}

QString ClampTypeBasics::getClampTypeName(quint8 type)
{
    QString clampName;
    switch (type)
    {
    case CL120A:
        clampName = QString("CL120A");
        break;
    case CL300A:
        clampName = QString("CL300A");
        break;
    case CL1000A:
        clampName  = QString("CL1000A");
        break;
    case EMOB32:
        clampName = QString("EMOB32");
        break;
    case EMOB200DC:
        clampName = QString("EMOB200DC");
        break;
    case EMOB80:
        clampName = QString("EMOB80");
        break;
    case RC3000:
        clampName = QString("RC3000");
        break;
    case CL200ADC1000VDC:
        clampName = QString("CL200ADC1000VDC");
        break;
    case CL1000VDC:
        clampName = QString("CL1000VDC");
        break;
    case CL8ADC1000VDC:
        clampName = QString("CL8ADC1000VDC");
        break;
    case CL800ADC1000VDC:
        clampName = QString("CL800ADC1000VDC");
        break;
    case EMOB500DC:
        clampName = QString("EMOB500DC");
        break;
    case EMOB750DC:
        clampName = QString("EMOB750DC");
        break;
    case EMOB500_01DC:
        clampName = QString("EMOB500-01DC");
        break;
    case CL8ADC1400VDC:
        clampName = QString("CL8ADC1400VDC");
        break;
    case CL800ADC1400VDC:
        clampName = QString("CL800ADC1400VDC");
        break;
    case CL1200ADC1400VDC:
        clampName = QString("CL1200ADC1400VDC");
        break;
    case CL1400VDC:
        clampName = QString("CL1400VDC");
        break;
    default:
        clampName = QString("Undefined");
    }
    return clampName;
}

int ClampTypeBasics::rangeFlagsExtern()
{
    return modeAC | Clamp;
}

int ClampTypeBasics::rangeFlagsExternDc()
{
    return rangeFlagsExtern() | modeDC;
}
