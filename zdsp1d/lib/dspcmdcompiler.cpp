#include "dspcmdcompiler.h"

DspCmdCompiler::DspCmdCompiler(DspVarResolver *varResolver, int dspInterruptId) :
    m_varResolver(varResolver),
    m_dspInterruptId(dspInterruptId)
{
}

DspCmdWithParamsCompiled DspCmdCompiler::compileOneCmdLine(const QString &cmdLine,
                                                           const AbstractDspCompilerSupportPtr &compilerSupport,
                                                           bool &ok)
{
    ok = true;
    cParse cmdParser;
    cmdParser.SetDelimiter("(,)"); // setze die trennzeichen für den parser
    cmdParser.SetWhiteSpace(" (,)");

    const QChar* charCmdLine = cmdLine.data();
    const QString &cmdCode = cmdParser.GetKeyword(&charCmdLine); // das 1. keyword muss ein befehlscode sein
    DspCmdDecodingDetails *dspcmd = DspStaticData::findDspCmd(cmdCode);
    if (dspcmd) {
        QStringList paramNames;
        short paramValues[3];

        switch (dspcmd->CmdClass) {
        case CMD: // command / no parameters
        {
            ok &= compilerSupport->addCmdToRaw(cmdLine, paramNames, paramValues, dspcmd, m_varResolver);
            ok &= areThereNoFurtherKeywords(cmdParser, charCmdLine);
            DspCmdWithParamsCompiled lcmd;
            if (ok)
                lcmd = DspCmdWithParamsCompiled(dspcmd->CmdCode);
            return lcmd;
        }
        case CMD1i16: // command, one i16 parameter
        {
            const QString &param = cmdParser.GetKeyword(&charCmdLine);
            paramNames.append(param);
            ok &= ( (paramValues[0] = m_varResolver->getVarOffset(param)) > -1); // -1 ist fehlerbedingung
            ok &= compilerSupport->addCmdToRaw(cmdLine, paramNames, paramValues, dspcmd, m_varResolver);
            ok &= areThereNoFurtherKeywords(cmdParser, charCmdLine);
            DspCmdWithParamsCompiled lcmd;
            if (ok)
                lcmd = DspCmdWithParamsCompiled(dspcmd->CmdCode,(ushort)paramValues[0]);
            return lcmd;
        }
        case CMD2i16: // command, two i16 parameters
        {
            for (int i=0; i<2; i++) {
                const QString &param = cmdParser.GetKeyword(&charCmdLine);
                paramNames.append(param);
                ok &= ( (paramValues[i] = m_varResolver->getVarOffset(param)) > -1);
            }
            ok &= compilerSupport->addCmdToRaw(cmdLine, paramNames, paramValues, dspcmd, m_varResolver);
            ok &= areThereNoFurtherKeywords(cmdParser, charCmdLine);
            DspCmdWithParamsCompiled lcmd;
            if (ok) {
                lcmd = DspCmdWithParamsCompiled(dspcmd->CmdCode, (ushort)paramValues[0], (ushort)paramValues[1]);
                if (dspcmd->modify)
                    lcmd.w[1] = (lcmd.w[1] & 0xFFFF) | (m_dspInterruptId << 16);
            }
            return lcmd;
        }
        case CMD3i16: // command, three i16 parameters
        {
            for (int i=0; i<3; i++) {
                const QString &param = cmdParser.GetKeyword(&charCmdLine);
                paramNames.append(param);
                ok &= ( (paramValues[i] = m_varResolver->getVarOffset(param)) > -1);
            }
            ok &= compilerSupport->addCmdToRaw(cmdLine, paramNames, paramValues, dspcmd, m_varResolver);
            ok &= areThereNoFurtherKeywords(cmdParser, charCmdLine);
            DspCmdWithParamsCompiled lcmd;
            if (ok) {
                lcmd = DspCmdWithParamsCompiled( dspcmd->CmdCode, (ushort)paramValues[0], (ushort)paramValues[1], (ushort)paramValues[2]);
                if (dspcmd->modify)
                    lcmd.w[1] = (lcmd.w[1] & 0xFFFF) | (m_dspInterruptId << 16);
            }
            return lcmd;
        }
        case CMD1i32: // command, one i32 parameter (USERMEMOFFSET / DSPMEMOFFSET only)
        {
            long par;
            const QString &param = cmdParser.GetKeyword(&charCmdLine);
            ok &= ( (par = m_varResolver->getVarOffset(param)) > -1);
            ok &= compilerSupport->addCmdToRaw1Param(cmdLine, par, dspcmd);
            ok &= areThereNoFurtherKeywords(cmdParser, charCmdLine);
            DspCmdWithParamsCompiled lcmd;
            if (ok)
                lcmd = DspCmdWithParamsCompiled(dspcmd->CmdCode,(ulong)par);
            return lcmd;
        }
        case CMD1i161fi32:
        {
            short par1;
            const QString &param1 = cmdParser.GetKeyword(&charCmdLine);
            ok &= ( (par1 = m_varResolver->getVarOffset(param1)) > -1); // -1 ist fehlerbedingung
            DspCmdWithParamsCompiled lcmd;
            if (!(ok))
                return lcmd; // wenn fehler -> fertig
            const QString &param2 = cmdParser.GetKeyword(&charCmdLine);
            long par2 = param2.toLong(&ok); // test auf integer
            if (!ok)
                par2 = param2.toLong(&ok, 16); // test auf hex
            if (!ok)  {
                float tf = param2.toFloat(&ok);
                if (!ok) {
                    par2 = m_varResolver->getVarOffset(param2);
                    if (par2 >= 0)
                        ok = true;
                }
                else {
                    const long* pl = reinterpret_cast<long*>(&tf); // float -> long cast hack
                    par2 = *pl;
                }
            }
            ok &= compilerSupport->addCmdToRaw2Params(cmdLine, dspcmd, par1, par2); // this needs love
            ok &= areThereNoFurtherKeywords(cmdParser, charCmdLine);
            if (ok)
                lcmd = DspCmdWithParamsCompiled(dspcmd->CmdCode,(ushort)par1,(ulong)par2);
            return lcmd;
        }
        }
    }
    ok = false;
    return DspCmdWithParamsCompiled();
}

bool DspCmdCompiler::compileCmds(const QString &cmdsSemicolonSeparated,
                                 QList<DspCmdWithParamsCompiled> &genCmdList,
                                 QString &err,
                                 const AbstractDspCompilerSupportPtr &compilerSupport)
{
    bool ok = true;
    genCmdList.clear();
    const QStringList cmds = cmdsSemicolonSeparated.split(';', Qt::SkipEmptyParts);
    for (const QString &cmd : cmds) {
        const QString cmdTrimmed = cmd.trimmed();
        if (isComment(cmdTrimmed))
            continue;
        genCmdList.append(compileOneCmdLine(cmdTrimmed, compilerSupport, ok));
        if (!ok) {
            err = cmd;
            break;
        }
    }
    return ok;
}

bool DspCmdCompiler::areThereNoFurtherKeywords(cParse &cmdParser, const QChar *charCmdLine)
{
    return cmdParser.GetKeyword(&charCmdLine).isEmpty();
}

bool DspCmdCompiler::isComment(const QString &cmdTrimmed)
{
    return cmdTrimmed.startsWith("COMMENT(") && cmdTrimmed.endsWith(")");
}
