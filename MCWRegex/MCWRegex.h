#ifndef _MCW_REGEX_H
#define _MCW_REGEX_H

#include <regex>
#include <string>
#include <extcomp.he>

#define LIB_RES_NAME 1000
#define RES_CONST_PREFIX 19999
#define RES_CONST_START 20000
#define RES_CONST_END 20009

const qshort cObject_Regex = 1;

const qlong cSetPatternFunction = 1;
const qlong cSetFlagsFunction = 2;
const qlong cMatchFunction = 3;
const qlong cMatchResultsFunction = 4;
const qlong cSearchFunction = 5;
const qlong cReplaceFunction = 6;
const qlong cSplitFunction = 7;
const qlong cGetErrorMessageFunction = 18;

const qlong kRegexFlagECMAScript = 0;
const qlong kRegexFlagBasic = 1;
const qlong kRegexFlagExtended = 2;
const qlong kRegexFlagAwk = 4;
const qlong kRegexFlagGrep = 8;
const qlong kRegexFlagEgrep = 16;
const qlong kRegexFlagIcase = 32;
const qlong kRegexFlagNoSubs = 64;
const qlong kRegexFlagOptimize = 128;
const qlong kRegexFlagCollate = 256;

class CRegex
{
private:
   std::string errorMessage;
   std::string compileError;
   std::wstring pattern;
   int flags;
   std::wregex regex;
   bool regexValid;

public:
   qobjinst mObjPtr;

public:
   CRegex(qobjinst pObjPtr);
   CRegex(qobjinst pObjPtr, const CRegex *src);
   ~CRegex();
   void setObject(qobjinst pObjPtr, const CRegex *src);

   qbool methodCall(EXTCompInfo *pEci);
   qbool setPattern(EXTCompInfo *pEci);
   qbool setFlags(EXTCompInfo *pEci);
   void getErrorMessage(EXTCompInfo *pEci);
   qbool match(EXTCompInfo *pEci);
   qbool matchResults(EXTCompInfo *pEci);
   qbool search(EXTCompInfo *pEci);
   qbool replace(EXTCompInfo *pEci);
   qbool split(EXTCompInfo *pEci);

private:
   bool compile();
   bool checkRegex();
   bool getStringParam(EXTCompInfo *pEci, qlong paramNum, std::wstring &value);
   EXTParamInfo *getReturnParam(EXTCompInfo *pEci, qlong paramNum);
   EXTqlist *getListParam(EXTCompInfo *pEci, qlong paramNum);
};

#endif
