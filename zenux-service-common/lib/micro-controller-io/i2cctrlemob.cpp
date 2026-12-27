#include "i2cctrlemob.h"
#include <i2cmuxerscopedonoff.h>

I2cCtrlEMOB::I2cCtrlEMOB(QString deviceNodeName,
                         quint8 i2cAddress,
                         quint8 i2cAddressMux,
                         qint8 muxChannel,
                         quint8 debugLevel) :
    m_ctrlIo(deviceNodeName, i2cAddress, debugLevel),
    m_i2cMuxer(I2cMultiplexerFactory::createPCA9547Muxer(deviceNodeName, i2cAddressMux, muxChannel))
{
}

enum hw_cmdcode
{
    readInstrumentSubType = 0x0010,
    hwSendPushbuttonPress = 0x0041,
    hwSendSwitchDischargeOnOff = 0x0047, // In CPU5975 code: Set_Quellensystem
    hwReadEmobLockState = 0x0060,
    hwGetErrorStatus    = 0x0062,
    hwClearErrorStatus = 0x0063,
    hwGetPruefGroessenStatus = 0x0064,
    hwReadDataForExchange = 0x0082,
    hwWriteDataForExchange = 0x0083
};

ZeraMControllerIoTemplate::atmelRM I2cCtrlEMOB::readEmobInstrumentSubType(QString &answer)
{
    I2cMuxerScopedOnOff i2cMuxerEnabled(m_i2cMuxer);
    return m_ctrlIo.readVariableLenText(readInstrumentSubType, answer);
}

ZeraMControllerIoTemplate::atmelRM I2cCtrlEMOB::sendPushbuttonPress()
{
    I2cMuxerScopedOnOff i2cMuxerEnabled(m_i2cMuxer);
    hw_cmd CMD(hwSendPushbuttonPress, 0, nullptr, 0);
    m_ctrlIo.writeCommand(&CMD);
    if (m_ctrlIo.getLastErrorMask() != 0)
        return ZeraMControllerIo::cmdexecfault;
    return ZeraMControllerIo::cmddone;
}

ZeraMControllerIoTemplate::atmelRM I2cCtrlEMOB::readEmobLockState(quint8 &status)
{
    I2cMuxerScopedOnOff i2cMuxerEnable(m_i2cMuxer);
    ZeraMControllerIo::atmelRM ret = ZeraMControllerIo::cmdexecfault;
    constexpr int AnswerLen = 2;
    quint8 answ[AnswerLen];
    hw_cmd CMD(hwReadEmobLockState, 0, nullptr, 0);
    m_ctrlIo.writeCommand(&CMD, answ, AnswerLen);
    if (m_ctrlIo.getLastErrorMask() == 0) {
        status = answ[0];
        ret = ZeraMControllerIo::cmddone;
    }
    return ret;
}

ZeraMControllerIoTemplate::atmelRM I2cCtrlEMOB::readEmobErrorStatus(quint16 &errFlags)
{
    I2cMuxerScopedOnOff i2cMuxerEnable(m_i2cMuxer);
    ZeraMControllerIo::atmelRM ret = ZeraMControllerIo::cmdexecfault;
    constexpr int AnswerLen = 3;
    quint8 answ[AnswerLen];
    hw_cmd CMD(hwGetErrorStatus, 0, nullptr, 0);
    m_ctrlIo.writeCommand(&CMD, answ, AnswerLen);
    if (m_ctrlIo.getLastErrorMask() == 0) {
        errFlags = static_cast<quint16>(answ[0] << 8) + answ[1];
        ret = ZeraMControllerIo::cmddone;
    }
    return ret;
}

ZeraMControllerIoTemplate::atmelRM I2cCtrlEMOB::clearErrorStatus()
{
    I2cMuxerScopedOnOff i2cMuxerEnabled(m_i2cMuxer);
    hw_cmd CMD(hwClearErrorStatus, 0, nullptr, 0);
    m_ctrlIo.writeCommand(&CMD);
    if (m_ctrlIo.getLastErrorMask() != 0)
        return ZeraMControllerIo::cmdexecfault;
    return ZeraMControllerIo::cmddone;
}

ZeraMControllerIoTemplate::atmelRM I2cCtrlEMOB::readExchangeData(QByteArray &answer)
{
    I2cMuxerScopedOnOff i2cMuxerEnabled(m_i2cMuxer);
    return m_ctrlIo.readVariableLenData(hwReadDataForExchange, 0, answer);
}

ZeraMControllerIoTemplate::atmelRM I2cCtrlEMOB::writeExchangeData(QByteArray &data, int senderId)
{
    I2cMuxerScopedOnOff i2cMuxerEnabled(m_i2cMuxer);
    data.prepend(senderId);;
    quint16 len = data.size();
    if (len < 1)
        return ZeraMControllerIo::cmdfault;
    hw_cmd CMD(hwWriteDataForExchange, 0, reinterpret_cast<quint8*>(data.data()), len);
    m_ctrlIo.writeCommand(&CMD);
    if (m_ctrlIo.getLastErrorMask() != 0)
        return ZeraMControllerIo::cmdexecfault;
    return ZeraMControllerIo::cmddone;
}

ZeraMControllerIoTemplate::atmelRM I2cCtrlEMOB::switchDischargeOnOff(bool on)
{
    I2cMuxerScopedOnOff i2cMuxerEnabled(m_i2cMuxer);
    // taken from https://github.com/ZeraGmbH/CPU5975/blob/367c7ea185bae996691f3b4baa1e992620ef7583/CPU5975/CPU5975_Commands.h#L98
    enum en_setting_Quellensystem {
        bp_Quellensystem_set_Entladewiderstand,
        // max. 8 Entries
    };
    // As soon as there is more than one bit in this command, the current bitmask
    // has to be made persistent state in here
    quint8 param = on ? (1 << bp_Quellensystem_set_Entladewiderstand) : 0;
    hw_cmd CMD(hwSendSwitchDischargeOnOff, 0, &param, 1);
    m_ctrlIo.writeCommand(&CMD);
    if (m_ctrlIo.getLastErrorMask() != 0)
        return ZeraMControllerIo::cmdexecfault;
    return ZeraMControllerIo::cmddone;
}

ZeraMControllerIoTemplate::atmelRM I2cCtrlEMOB::readEmobPruefgroessenState(quint16 &status)
{
    I2cMuxerScopedOnOff i2cMuxerEnable(m_i2cMuxer);
    ZeraMControllerIo::atmelRM ret = ZeraMControllerIo::cmdexecfault;
    constexpr int AnswerLen = 3;
    quint8 answ[AnswerLen];
    hw_cmd CMD(hwGetPruefGroessenStatus, 0, nullptr, 0);
    m_ctrlIo.writeCommand(&CMD, answ, AnswerLen);
    if (m_ctrlIo.getLastErrorMask() == 0) {
        status = static_cast<quint16>(answ[0] << 8) + answ[1];
        ret = ZeraMControllerIo::cmddone;
    }
    return ret;
}
