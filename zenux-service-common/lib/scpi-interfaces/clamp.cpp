#include "clamp.h"
#include "clamprangefactory.h"
#include "adjflags.h"
#include "adjdataitemscpi.h"
#include "adjrangescpi.h"
#include "zscpi_response_definitions.h"

enum Commands
{
    cmdSerial,
    cmdVersion,
    cmdType,
    cmdName,
    cmdFlashWrite,
    cmdFlashRead,
    cmdFlashReset,
    cmdChksum,
    cmdXMLWrite,
    cmdXMLRead,
    cmdStatAdjustment
};

cClamp::cClamp(PCBServer *server,
               SenseInterfaceCommon *senseInterface,
               const SenseSystem::cChannelSettings *chSettings,
               EepromI2cDeviceInterfacePtr adjMemory,
               quint8 ctrlChannelSecondary) :
    ScpiConnection(server->getSCPIInterface()),
    m_pSenseInterface(senseInterface),
    m_chSettings(chSettings),
    m_nCtrlChannelSecondary(ctrlChannelSecondary),
    m_adjReadWrite(std::move(adjMemory))
{
    quint8 type = ClampTypeBasics::readClampType(m_adjReadWrite);
    initClamp(type);
    // we need an adjustment interface in whatever state the clamp connected is
    addSystAdjInterface();

    // This blocks us from getting free of server
    // Problem: clamps are generated dynamically all other interfaces are setup once
    connect(this, &ScpiConnection::cmdExecutionDone, server, &PCBServer::sendProtoAnswer);
    connect(server, &PCBServer::removeSubscribers, this, &ScpiConnection::onRemoveSubscribers);

    if (type != ClampTypeBasics::undefined) {
        importClampAdjData();
        addSense();
        addSenseInterface();
    }
}

cClamp::~cClamp()
{
    removeAllRanges();
}

QString cClamp::getChannelName() const
{
    return m_chSettings->m_nameMx;
}

QString cClamp::getChannelNameSecondary() const
{
    return m_ranges.m_channelNameSecondary;
}

QString cClamp::getSerial()
{
    return m_sSerial;
}

void cClamp::executeProtoScpi(int cmdCode, const ProtonetCommandPtr &protoCmd)
{
    switch (cmdCode) {
    case cmdSerial:
        protoCmd->m_sOutput = scpiReadWriteSerial(protoCmd->m_sInput);
        break;
    case cmdVersion:
        protoCmd->m_sOutput = scpiReadWriteVersion(protoCmd->m_sInput);
        break;
    case cmdType:
        protoCmd->m_sOutput = scpiReadWriteType(protoCmd->m_sInput);
        break;
    case cmdName:
        protoCmd->m_sOutput = scpiReadName(protoCmd->m_sInput);
        break;
    case cmdFlashWrite:
        protoCmd->m_sOutput = scpiWriteFlash(protoCmd->m_sInput);
        break;
    case cmdFlashRead:
        protoCmd->m_sOutput = scpiReadFlash(protoCmd->m_sInput);
        break;
    case cmdFlashReset:
        protoCmd->m_sOutput = scpiResetFlash(protoCmd->m_sInput);
        break;
    case cmdChksum:
        protoCmd->m_sOutput = scpiReadChksum(protoCmd->m_sInput);
        break;
    case cmdXMLWrite:
        protoCmd->m_sOutput = scpiWriteXML(protoCmd->m_sInput);
        break;
    case cmdXMLRead:
        protoCmd->m_sOutput = scpiReadXML(protoCmd->m_sInput);
        break;
    case cmdStatAdjustment:
        protoCmd->m_sOutput = scpiReadAdjStatus(protoCmd->m_sInput);
        break;
    }
    if (protoCmd->m_bwithOutput) {
        emit cmdExecutionDone(protoCmd);
    }
}

bool cClamp::exportClampAdjData(QDateTime dateTimeWrite)
{
    QByteArray ba;
    QDataStream stream(&ba,QIODevice::ReadWrite);
    stream.setVersion(QDataStream::Qt_5_4);
    m_AdjDateTime = dateTimeWrite;
    quint32 count = 0;
    quint16 chksum = 0;

    stream << count; // first we write place holders for count and chksum this is the same for each adjflash object
    stream << chksum;
    stream << m_nType;

    // flags & clamp type name for sake of compatibilty
    quint32 futureFlags = 0;
    stream << futureFlags;
    stream << ClampTypeBasics::getClampTypeName(m_nType);

    stream << m_sVersion; // version
    stream << m_sSerial; //  serial
    stream << m_AdjDateTime.toString(Qt::TextDate); // date, time
    for(auto range : qAsConst(m_ranges.m_rangeList)) {
        stream << range->getRangeName();
        range->getJustData()->getAdjGroupData().toStream(stream);
    }
    for(auto range : qAsConst(m_ranges.m_rangeListSecondary)) {
        stream << range->getRangeName();
        range->getJustData()->getAdjGroupData().toStream(stream);
    }
    m_adjReadWrite.setData(ba);
    return m_adjReadWrite.writeData();
}

bool cClamp::importClampAdjData()
{
    if(m_adjReadWrite.readData()) {
        QByteArray ba = m_adjReadWrite.getData();
        QDataStream stream(&ba, QIODevice::ReadOnly);
        stream.setVersion(QDataStream::Qt_5_4);

        stream.skipRawData(6);
        stream >> m_nType;

        // flags & clamp type name for sake of compatibilty
        quint32 futureFlags = 0;
        stream >> futureFlags;
        QString clampTypeNameDummy;
        stream >> clampTypeNameDummy;

        stream >> m_sVersion;
        stream >> m_sSerial;
        QString adjDateTimeStr;
        stream >> adjDateTimeStr;

        int n = 0;
        m_AdjDateTime = QDateTime::fromString(adjDateTimeStr);
        while (!stream.atEnd()) {
            QString rngName;
            stream >> rngName;
            AdjDataRange rangeAdjData;
            rangeAdjData.fromStream(stream);
            SenseRangeCommon* range = getRange(rngName);
            if (range != nullptr) {
                n++;
                range->getJustData()->setAdjGroupData(rangeAdjData);
            }
        }
        return (n == m_ranges.m_rangeList.count() + m_ranges.m_rangeListSecondary.count()); // it's ok if we found data for all ranges in our list
    }
    return false;
}

QString cClamp::exportXMLString(int indent)
{
    if(!isValidType()) // Hmm: Why other than ClampTypeStatics::isValidClampType???
        return QString();

    QDomDocument justqdom (QString("ClampAdjustmentData"));

    QDomElement pcbtag = justqdom.createElement( "CLAMP" );
    justqdom.appendChild( pcbtag );

    QDomElement tag = justqdom.createElement( "Type" );
    pcbtag.appendChild( tag );
    QDomText t = justqdom.createTextNode(ClampTypeBasics::getClampTypeName(m_nType));
    tag.appendChild( t );

    tag = justqdom.createElement( "VersionNumber" );
    pcbtag.appendChild( tag );
    t = justqdom.createTextNode(m_sVersion);
    tag.appendChild( t );

    tag = justqdom.createElement( "SerialNumber" );
    pcbtag.appendChild( tag );
    t = justqdom.createTextNode(m_sSerial);
    tag.appendChild( t );

    tag = justqdom.createElement( "Date" );
    pcbtag.appendChild( tag );
    QDateTime currentDateTime = QDateTime::currentDateTime();
    QDate d = currentDateTime.date();
    t = justqdom.createTextNode(d.toString(Qt::TextDate));
    tag.appendChild( t );

    tag = justqdom.createElement( "Time" );
    pcbtag.appendChild( tag );
    QTime ti = currentDateTime.time();
    t = justqdom.createTextNode(ti.toString(Qt::TextDate));
    tag.appendChild( t );

    QDomElement adjtag = justqdom.createElement( "Adjustment" );
    pcbtag.appendChild( adjtag );

    QDomElement chksumtag = justqdom.createElement("Chksum");
    adjtag.appendChild(chksumtag);
    t = justqdom.createTextNode(QString("0x%1").arg(m_adjReadWrite.getChecksum(), 0, 16));
    chksumtag.appendChild(t);

    QDomElement typeTag = justqdom.createElement( "Sense");
    adjtag.appendChild(typeTag);

    for(auto range : qAsConst(m_ranges.m_rangeList)) {
        exportRangeXml(justqdom, typeTag, range);
    }
    for(auto range : qAsConst(m_ranges.m_rangeListSecondary)) {
        exportRangeXml(justqdom, typeTag, range);
    }
    return justqdom.toString(indent);
}

const SenseSystem::cChannelSettings *cClamp::getChannelSettings() const
{
    return m_chSettings;
}

bool cClamp::importXMLDocument(QDomDocument *qdomdoc, bool ignoreType)
{
    return importXMLDocumentStatic(qdomdoc, ignoreType,
                                   m_nType, m_sSerial, m_sVersion, m_ranges.m_rangeList, m_ranges.m_rangeListSecondary);
}

bool cClamp::importXMLDocumentStatic(QDomDocument *qdomdoc, bool ignoreType,
                                     quint8 clamptype, QString &serialNo, QString &version,
                                     const QList<SenseRangeCommon *> &rangeList, const QList<SenseRangeCommon *> &rangeListSecondary)
{
    QDateTime DateTime; // useless - TBD
    QDomDocumentType TheDocType = qdomdoc->doctype ();
    if(TheDocType.name() != QString("ClampAdjustmentData")) {
        qCritical("justdata import, wrong xml documentype");
        return false;
    }

    QDomElement rootElem = qdomdoc->documentElement();
    QDomNodeList nl = rootElem.childNodes();
    bool TypeOK = false;
    bool VersionNrOK = false;
    bool SerialNrOK = false;
    bool DateOK = false;
    bool TimeOK = false;

    for (int i = 0; i < nl.length() ; i++) {
        QDomNode qdNode = nl.item(i);
        QDomElement qdElem = qdNode.toElement();
        if ( qdElem.isNull() ) {
            qCritical("Justdata import, format error in xml file");
            return false;
        }
        QString tName = qdElem.tagName();
        if (tName == "Type") {
            if (ignoreType) {
                TypeOK = true;
            }
            else {
                TypeOK = qdElem.text() == ClampTypeBasics::getClampTypeName(clamptype);
                if (!TypeOK) {
                    qCritical("Justdata import, wrong type information in xml file");
                    return false;
                }
            }
        }
        else if (tName == "SerialNumber") {
            SerialNrOK = true;
            serialNo = qdElem.text();
        }
        else if (tName == "VersionNumber") {
            VersionNrOK = true;
            version = qdElem.text();
        }
        else if (tName=="Date") {
            QDate d = QDate::fromString(qdElem.text(),Qt::TextDate);
            DateTime.setDate(d);
            DateOK = true;
        }
        else if (tName=="Time") {
            QTime t = QTime::fromString(qdElem.text(),Qt::TextDate);
            DateTime.setTime(t);
            TimeOK = true;
        }
        else if (tName == "Adjustment") {
            if ( TypeOK && VersionNrOK && SerialNrOK && DateOK && TimeOK) {
                bool done = false;
                QDomNodeList adjChildNl = qdElem.childNodes();
                for (qint32 j = 0; j < adjChildNl.length(); j++) {
                    qdNode = adjChildNl.item(j);
                    if (qdNode.toElement().tagName() == "Sense") {// we look for the sense entry

                        done = true;
                        QDomNodeList sensNl = qdNode.childNodes(); // we iterate over all ranges
                        SenseRangeCommon* rngPtr = nullptr;
                        for (qint32 j = 0; j < sensNl.length(); j++) {
                            QDomNode RangeJustNode = sensNl.item(j);
                            qdElem = RangeJustNode.toElement();
                            QString tName = qdElem.tagName();
                            if (tName == "Range") {
                                QDomNodeList rngJustNl = RangeJustNode.childNodes();
                                for (qint32 k = 0; k < rngJustNl.length(); k++) {
                                    QDomNode RangeJustNode = rngJustNl.item(k);

                                    qdElem = RangeJustNode.toElement();
                                    tName = qdElem.tagName();
                                    if (tName == "Name") {
                                        QString Name = qdElem.text();
                                        rngPtr = getRangeStatic(Name, rangeList, rangeListSecondary);
                                    }

                                    AdjDataItemScpi* pJustData = nullptr;
                                    if (rngPtr != 0)
                                        pJustData = rngPtr->getJustData()->getAdjInterface(tName);
                                    if (pJustData) {
                                        QDomNodeList jdataNl = RangeJustNode.childNodes();
                                        for (qint32 k = 0; k < jdataNl.count(); k++) {
                                            QDomNode jTypeNode = jdataNl.item(k);
                                            QString jTypeName = jTypeNode.toElement().tagName();
                                            QString jdata = jTypeNode.toElement().text();
                                            if (jTypeName == "Status") {
                                                pJustData->statusFromString(jdata);
                                            }
                                            else if (jTypeName == "Coefficients") {
                                                pJustData->coefficientsFromString(jdata);
                                            }
                                            if (jTypeName == "Nodes") {
                                                pJustData->nodesFromString(jdata);
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                if (!done) {
                    return done;
                }
            }
            else {
                qCritical("Justdata import, xml file contains strange data");
                return false;
            }
        }
        else {
            qCritical("justdata import, xml file contains strange data");
            return false;
        }
    }
    return true;
}

bool cClamp::importXmlForSerialNo(QDomDocument *qdomdoc, QString &serialNo)
{
    serialNo = ClampDefaultSerNo;
    QString version = ClampDefaultVersion;
    quint8 type = ClampTypeBasics::undefined;
    return importXMLDocumentStatic(qdomdoc, true,
                                   type, serialNo, version,
                                   QList<SenseRangeCommon *>(), QList<SenseRangeCommon *>());
}

bool cClamp::importXMLDocument(QDomDocument *qdomdoc)
{
    return importXMLDocument(qdomdoc, false);
}

bool cClamp::isValidType()
{
    return ClampTypeBasics::getClampTypeName(ClampTypeBasics::undefined) != ClampTypeBasics::getClampTypeName(m_nType);
}

quint8 cClamp::getAdjStatus()
{
    // Out of order clamps - e.g with non-working EEPROM
    // have an empty range list. To avoid reporting them
    // hey I can't do anything for you but I am adjusted,
    // bail out early
    if(m_ranges.m_rangeList.count() == 0) {
        return Adjustment::notAdjusted;
    }

    quint8 stat = 255;
    for(auto range : qAsConst(m_ranges.m_rangeList))
        stat &= range->getAdjustmentStatus80Mask();
    for(auto range : qAsConst(m_ranges.m_rangeListSecondary))
        stat &= range->getAdjustmentStatus80Mask();
    if ((stat & Adjustment::AdjustedMask)== 0)
        return Adjustment::notAdjusted;
    else
        return Adjustment::adjusted;
}

void cClamp::initClamp(quint8 type)
{
    m_nType = type;
    m_ranges = ClampRangeFactory::createRanges(type, m_scpiInterface, m_pSenseInterface, getChannelName(), m_nCtrlChannelSecondary);

    if(!m_ranges.m_rangeList.isEmpty() || !m_ranges.m_rangeListSecondary.isEmpty())
        qInfo("Clamp type: %s", qPrintable(ClampTypeBasics::getClampTypeName(type)));
    else
        qCritical("Unkown clamp type %u - no ranges set!", type);
}


void cClamp::addSense()
{
    m_pSenseInterface->getChannel(getChannelName())->addRangeList(m_ranges.m_rangeList);
    if(!m_ranges.m_channelNameSecondary.isEmpty())
        m_pSenseInterface->getChannel(m_ranges.m_channelNameSecondary)->addRangeList(m_ranges.m_rangeListSecondary);
}

void cClamp::addSenseInterface()
{
    for(SenseRangeCommon *range : qAsConst(m_ranges.m_rangeList)) {
        range->initSCPIConnection(QString("SENSE:%1").arg(getChannelName()));
        connect(range, &SenseRangeCommon::cmdExecutionDone, this, &cClamp::cmdExecutionDone);
    }
    for(SenseRangeCommon *range : qAsConst(m_ranges.m_rangeListSecondary)) {
        range->initSCPIConnection(QString("SENSE:%1").arg(m_ranges.m_channelNameSecondary));
        connect(range, &SenseRangeCommon::cmdExecutionDone, this, &cClamp::cmdExecutionDone);
    }
}

void cClamp::addSystAdjInterface()
{
    addSystAdjInterfaceChannel(getChannelName());
    if(!m_ranges.m_channelNameSecondary.isEmpty()) {
        addSystAdjInterfaceChannel(m_ranges.m_channelNameSecondary);
    }
}

void cClamp::addSystAdjInterfaceChannel(const QString &channelName)
{
    QString cmdParent = QString("SYSTEM:CLAMP:%1").arg(channelName);
    addDelegate(cmdParent, "SERIALNUMBER", SCPI::isQuery | SCPI::isCmdwP, m_scpiInterface, cmdSerial);
    addDelegate(cmdParent, "VERSION", SCPI::isQuery | SCPI::isCmdwP, m_scpiInterface, cmdVersion);
    addDelegate(cmdParent, "TYPE",SCPI::isQuery | SCPI::isCmdwP, m_scpiInterface, cmdType);
    addDelegate(cmdParent, "NAME",SCPI::isQuery, m_scpiInterface, cmdName);

    cmdParent = QString("SYSTEM:ADJUSTMENT:CLAMP:%1:FLASH").arg(channelName);
    addDelegate(cmdParent,"WRITE", SCPI::isCmd, m_scpiInterface, cmdFlashWrite);
    addDelegate(cmdParent,"READ", SCPI::isCmd, m_scpiInterface, cmdFlashRead);
    addDelegate(cmdParent,"CHKSUM", SCPI::isQuery, m_scpiInterface, cmdChksum);
    addDelegate(cmdParent,"RESET", SCPI::isCmd, m_scpiInterface, cmdFlashReset);

    cmdParent = QString("SYSTEM:ADJUSTMENT:CLAMP:%1:XML").arg(channelName);
    addDelegate(cmdParent,"WRITE", SCPI::isCmd, m_scpiInterface, cmdXMLWrite);
    addDelegate(cmdParent,"READ", SCPI::isCmd, m_scpiInterface, cmdXMLRead);

    // Do we need this really? There ws hoplug indication introduced long time ago
    cmdParent = QString("STATUS:CLAMP:%1").arg(channelName);
    addDelegate(cmdParent, "ADJUSTMENT", SCPI::isQuery, m_scpiInterface, cmdStatAdjustment);
}

SenseRangeCommon *cClamp::getRange(const QString &name)
{
    return getRangeStatic(name, m_ranges.m_rangeList, m_ranges.m_rangeListSecondary);
}

SenseRangeCommon *cClamp::getRangeStatic(const QString &name,
                                         const QList<SenseRangeCommon*> &rangeList,
                                         const QList<SenseRangeCommon*> &rangeListSecondary)
{
    SenseRangeCommon* rangeFound = nullptr;
    for(auto range : rangeList) {
        if (range->getRangeName() == name) {
            rangeFound = range;
            break;
        }
    }
    if(!rangeFound) {
        for(auto range : rangeListSecondary) {
            if (range->getRangeName() == name) {
                rangeFound = range;
                break;
            }
        }
    }
    return rangeFound;
}

void cClamp::removeAllRanges()
{
    if(m_pSenseInterface) {
        // first we remove the already set ranges
        m_pSenseInterface->getChannel(getChannelName())->removeRangeList(m_ranges.m_rangeList);
        if(!m_ranges.m_channelNameSecondary.isEmpty()) {
            m_pSenseInterface->getChannel(m_ranges.m_channelNameSecondary)->removeRangeList(m_ranges.m_rangeListSecondary);
        }
    }
    // then we delete them what automatically destroys their interfaces
    for(auto* range : qAsConst(m_ranges.m_rangeList)) {
        delete range; // the ClampSenseRange objects will also remove their interfaces including that for adjustment data
    }
    m_ranges.m_rangeList.clear();
    for(auto* range : qAsConst(m_ranges.m_rangeListSecondary)) {
        delete range;
    }
    m_ranges.m_rangeListSecondary.clear();
}

void cClamp::exportRangeXml(QDomDocument &justqdom, QDomElement &typeTag, SenseRangeCommon *range)
{
    QDomElement rtag = justqdom.createElement("Range");
    typeTag.appendChild( rtag );

    QDomElement nametag = justqdom.createElement("Name");
    rtag.appendChild(nametag);

    QDomText t = justqdom.createTextNode(range->getRangeName());
    nametag.appendChild( t );

    QDomElement gpotag;
    const QStringList listAdjTypes = QStringList() << "Gain" << "Phase" << "Offset";
    for(const auto &adjType : listAdjTypes) {
        gpotag = justqdom.createElement(adjType);
        rtag.appendChild(gpotag);
        AdjDataItemScpi* adjDataInterface = range->getJustData()->getAdjInterface(adjType);
        QDomElement tag = justqdom.createElement("Status");
        QString jdata = adjDataInterface->statusToString();
        t = justqdom.createTextNode(jdata);
        gpotag.appendChild(tag);
        tag.appendChild(t);
        tag = justqdom.createElement("Coefficients");
        gpotag.appendChild(tag);
        jdata = adjDataInterface->coefficientsToString();
        t = justqdom.createTextNode(jdata);
        tag.appendChild(t);
        tag = justqdom.createElement("Nodes");
        gpotag.appendChild(tag);
        jdata = adjDataInterface->nodesToString();
        t = justqdom.createTextNode(jdata);
        tag.appendChild(t);
    }
}

QString cClamp::scpiReadWriteSerial(QString& scpi)
{
    QString answer;
    cSCPICommand cmd =scpi;
    if (cmd.isQuery()) {
        answer = m_sSerial;
    }
    else {
        if (cmd.isCommand(1)) {
            QString serial = cmd.getParam(0);
            if (serial.length() <= 10) {
                m_sSerial = serial;
                answer = ZSCPI::scpiAnswer[ZSCPI::ack];
            }
            else {
                answer = ZSCPI::scpiAnswer[ZSCPI::errval];
            }
        }
        else {
            answer = ZSCPI::scpiAnswer[ZSCPI::nak];
        }
    }
    return answer;
}


QString cClamp::scpiReadWriteVersion(QString &scpi)
{
    QString answer;
    cSCPICommand cmd =scpi;
    if (cmd.isQuery()) {
        answer = m_sVersion;
    }
    else {
        if (cmd.isCommand(1)) {
            QString version = cmd.getParam(0);
            if (version.length() == 4) {
                m_sVersion = version;
                answer = ZSCPI::scpiAnswer[ZSCPI::ack];
            }
            else {
                answer = ZSCPI::scpiAnswer[ZSCPI::errval];
            }
        }
        else {
            answer = ZSCPI::scpiAnswer[ZSCPI::nak];
        }
    }
    return answer;
}


QString cClamp::scpiReadWriteType(QString& scpi)
{
    QString answer;
    cSCPICommand cmd =scpi;
    if (cmd.isQuery()) {
        answer = QString("%1").arg(m_nType);
    }
    else {
        if (cmd.isCommand(1)) {
            quint8 type = cmd.getParam(0).toInt();
            if (ClampTypeBasics::isValidClampType(type)) {
                removeAllRanges();
                initClamp(type);
                if (exportClampAdjData(QDateTime::currentDateTime())) {
                    addSense();
                    addSenseInterface();
                    answer = ZSCPI::scpiAnswer[ZSCPI::ack];
                }
                else {
                    answer = ZSCPI::scpiAnswer[ZSCPI::errexec];
                }
            }
            else {
                answer = ZSCPI::scpiAnswer[ZSCPI::errval];
            }
        }
        else {
            answer = ZSCPI::scpiAnswer[ZSCPI::nak];
        }
    }
    return answer;
}

QString cClamp::scpiReadName(QString& scpi)
{
    QString answer;
    cSCPICommand cmd =scpi;
    if (cmd.isQuery()) {
        answer = ClampTypeBasics::getClampTypeName(m_nType);
    }
    else {
        answer = ZSCPI::scpiAnswer[ZSCPI::nak];
    }
    return answer;
}

QString cClamp::scpiWriteFlash(QString& scpi)
{
    QString answer;
    cSCPICommand cmd = scpi;
    if (cmd.isCommand(1) && (cmd.getParam(0) == "")) {
        if (exportClampAdjData(QDateTime::currentDateTime())) {
            answer = ZSCPI::scpiAnswer[ZSCPI::ack];
        }
        else {
            answer = ZSCPI::scpiAnswer[ZSCPI::errexec];
        }
    }
    else {
        answer = ZSCPI::scpiAnswer[ZSCPI::nak];
    }
    return answer;
}

QString cClamp::scpiReadFlash(QString& scpi)
{
    QString answer;
    cSCPICommand cmd = scpi;
    if (cmd.isCommand(1) && (cmd.getParam(0) == "")) {
        if (ClampTypeBasics::readClampType(m_adjReadWrite) == m_nType) { // we first look whether the type matches
            importClampAdjData();
            answer = ZSCPI::scpiAnswer[ZSCPI::ack];
        }
        else {
            answer = ZSCPI::scpiAnswer[ZSCPI::errexec];
        }
    }
    else {
        answer = ZSCPI::scpiAnswer[ZSCPI::nak];
    }
    return answer;
}

QString cClamp::scpiResetFlash(QString &scpi)
{
    QString answer;
    cSCPICommand cmd = scpi;
    if (cmd.isCommand(1) && (cmd.getParam(0) == "")) {
        if (m_adjReadWrite.resetData()) {
            answer = ZSCPI::scpiAnswer[ZSCPI::ack];
        }
        else {
            answer = ZSCPI::scpiAnswer[ZSCPI::errexec];
        }
    }
    else {
        answer = ZSCPI::scpiAnswer[ZSCPI::nak];
    }
    return answer;
}

QString cClamp::scpiReadChksum(QString& scpi)
{
    QString answer;
    cSCPICommand cmd = scpi;
    if (cmd.isQuery()) {
        answer = QString("0x%1").arg(m_adjReadWrite.getChecksum(),0,16); // hex output
    }
    else {
        answer = ZSCPI::scpiAnswer[ZSCPI::nak];
    }
    return answer;
}

QString cClamp::scpiWriteXML(QString &scpi)
{
    QString answer;
    cSCPICommand cmd = scpi;
    if (cmd.isCommand(1)) {
        QString filename = cmd.getParam(0);
        if (exportAdTojXMLFile(filename)) {
            answer = ZSCPI::scpiAnswer[ZSCPI::ack];
        }
        else {
            answer = ZSCPI::scpiAnswer[ZSCPI::errexec];
        }
    }
    else {
        answer = ZSCPI::scpiAnswer[ZSCPI::nak];
    }
    return answer;
}

QString cClamp::scpiReadXML(QString &scpi)
{
    QString answer;
    cSCPICommand cmd = scpi;
    if (cmd.isCommand(1)) {
        QString filename = cmd.getParam(0);
        if (importAdjXMLFile(filename)) {
            answer = ZSCPI::scpiAnswer[ZSCPI::ack];
        }
        else {
            answer = ZSCPI::scpiAnswer[ZSCPI::errexec];
        }
    }
    else {
        answer = ZSCPI::scpiAnswer[ZSCPI::nak];
    }
    return answer;
}

QString cClamp::scpiReadAdjStatus(QString &scpi)
{
    QString answer;
    cSCPICommand cmd = scpi;
    if (cmd.isQuery()) {
        answer = QString("%1").arg(getAdjStatus()); // hex output
    }
    else {
        answer = ZSCPI::scpiAnswer[ZSCPI::nak];
    }
    return answer;
}
