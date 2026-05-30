/*
** MCWRegex - Omnis / Regex Integration
** DLL Entry point
*/

#include "MCWRegex.h"
#include "Utils.h"
#include <memory>

const qshort VERSION_MAJOR = 1;
const qshort VERSION_MINOR = 6;

/*
** Global variables
*/
ECOobject oRegexObjects[] =
{
    {cObject_Regex, 2000, 0, 0}
};

ECOparam paramsSetPattern[] =
{
    {7000, fftCharacter, 0, 0}
};

ECOparam paramsSetFlags[] =
{
    {7001, fftInteger, 0, 0}
};

ECOparam paramsMatch[] =
{
    {7002, fftCharacter, 0, 0},
    {7003, fftBoolean,   0, 0}
};

ECOparam paramsMatchResults[] =
{
    {7002, fftCharacter, 0, 0},
    {7003, fftBoolean,   0, 0},
    {7004, fftList,      0, 0}
};

ECOparam paramsSearchResults[] =
{
    {7002, fftCharacter, 0, 0},
    {7004, fftList,      0, 0}
};

ECOparam paramsReplace[] =
{
    {7002, fftCharacter, 0, 0},
    {7006, fftCharacter, 0, 0},
    {7007, fftCharacter, 0, 0}
};

ECOparam paramsSplit[] =
{
    {7002, fftCharacter, 0, 0},
    {7004, fftList,      0, 0}
};

ECOmethodEvent oRegexFunctions[] =
{
    {cSetPatternFunction,      6000, fftBoolean,   sizeof(paramsSetPattern) / sizeof(ECOparam),    paramsSetPattern,    0, 0},
    {cSetFlagsFunction,        6001, fftBoolean,   sizeof(paramsSetFlags) / sizeof(ECOparam),      paramsSetFlags,      0, 0},
    {cMatchFunction,           6002, fftBoolean,   sizeof(paramsMatch) / sizeof(ECOparam),         paramsMatch,         0, 0},
    {cMatchResultsFunction,    6003, fftBoolean,   sizeof(paramsMatchResults) / sizeof(ECOparam),  paramsMatchResults,  0, 0},
    {cSearchFunction,          6004, fftBoolean,   sizeof(paramsSearchResults) / sizeof(ECOparam), paramsSearchResults, 0, 0},
    {cReplaceFunction,         6005, fftBoolean,   sizeof(paramsReplace) / sizeof(ECOparam),       paramsReplace,       0, 0},
    {cSplitFunction,           6006, fftBoolean,   sizeof(paramsSplit) / sizeof(ECOparam),         paramsSplit,         0, 0},
    {cGetErrorMessageFunction, 6017, fftCharacter, 0,                                              0,                   0, 0}
};

#define cFunctionsCount (sizeof(oRegexFunctions) / sizeof(ECOmethodEvent))
#define cObjectsCount (sizeof(oRegexObjects) / sizeof(ECOobject))

/*
** DLL entry point function
*/
extern "C" LRESULT OMNISWNDPROC MCWRegexWndProc(HWND hwnd, UINT Msg, WPARAM wParam, LPARAM lParam, EXTCompInfo *eci)
{
   ECOsetupCallbacks(hwnd, eci);

   switch (Msg) {
      case ECM_CONNECT:
         return EXT_FLAG_LOADED | EXT_FLAG_ALWAYS_USABLE | EXT_FLAG_REMAINLOADED | EXT_FLAG_NVOBJECTS;

      case ECM_DISCONNECT:
         break;

      case ECM_GETOBJECT:
         return ECOreturnObjects(gInstLib, eci, &oRegexObjects[0], cObjectsCount);

      case ECM_OBJCONSTRUCT:
         if (eci->mCompId == cObject_Regex) {
            CRegex *taskDialog = reinterpret_cast<CRegex *>(ECOfindNVObject(eci->mOmnisInstance, lParam));
            if (taskDialog == nullptr) {
               CRegex *obj = new CRegex(reinterpret_cast<qobjinst>(lParam));
               ECOinsertNVObject(eci->mOmnisInstance, lParam, reinterpret_cast<void *>(obj));
            }
            return qtrue;
         }
         return qfalse;

      case ECM_OBJDESTRUCT:
         if (eci->mCompId == cObject_Regex && wParam == ECM_WPARAM_OBJINFO) {
            void *object = ECOremoveNVObject(eci->mOmnisInstance, lParam);
            if (object) {
               CRegex *obj = reinterpret_cast<CRegex *>(object);
               delete obj;
               obj = nullptr;
            }
         }
         return qtrue;

      case ECM_OBJECT_COPY: {
         objCopyInfo *copyInfo = reinterpret_cast<objCopyInfo *>(lParam);
         CRegex *srcObject = reinterpret_cast<CRegex *>(ECOfindNVObject(eci->mOmnisInstance, copyInfo->mSourceObject));
         if (srcObject) {
            CRegex *destObj = reinterpret_cast<CRegex *>(ECOfindNVObject(eci->mOmnisInstance, copyInfo->mDestinationObject));
            if (destObj == nullptr) {
               destObj = new CRegex(reinterpret_cast<qobjinst>(copyInfo->mDestinationObject), srcObject);
               ECOinsertNVObject(eci->mOmnisInstance, copyInfo->mDestinationObject, reinterpret_cast<void *>(destObj));
            }
            else {
               destObj->setObject(reinterpret_cast<qobjinst>(copyInfo->mDestinationObject), srcObject);
            }
         }
         break;
      }

      case ECM_GETMETHODNAME:
         if (eci->mCompId == cObject_Regex) {
            return ECOreturnMethods(gInstLib, eci, &oRegexFunctions[0], cFunctionsCount);
         }
         return qtrue;

      case ECM_METHODCALL: {
         void *object = ECOfindNVObject(eci->mOmnisInstance, lParam);
         if (object) {
            if (eci->mCompId == cObject_Regex) {
               CRegex *regex = reinterpret_cast<CRegex *>(object);
               return regex->methodCall(eci);
            }
         }
         return qfalse;
      }

      case ECM_CONSTPREFIX: {
         EXTfldval exfldval;
         EXTParamInfo *newparam = ECOaddParam(eci, &exfldval);
         str80 conPrefix;
         RESloadString(gInstLib, RES_CONST_PREFIX, conPrefix);
         exfldval.setChar(conPrefix);
         return qtrue;
      }

      case ECM_GETCONSTNAME:
         return ECOreturnConstants(gInstLib, eci, RES_CONST_START, RES_CONST_END);

      case ECM_GETCOMPLIBINFO:
         return ECOreturnCompInfo(gInstLib, eci, LIB_RES_NAME, 0);

      case ECM_ISUNICODE:
         return qtrue;

      case ECM_GETVERSION:
         return ECOreturnVersion(VERSION_MAJOR, VERSION_MINOR);
   }

   return WNDdefWindowProc(hwnd, Msg, wParam, lParam, eci);
}

/*
** Constructor
*/
CRegex::CRegex(qobjinst pObjPtr) :
   mObjPtr(pObjPtr),
   flags(0)
{
}

/*
** Copy constructor
*/
CRegex::CRegex(qobjinst pObjPtr, const CRegex *sourceObject)
{
   setObject(pObjPtr, sourceObject);
}

/*
** Copy object
*/
void CRegex::setObject(qobjinst pObjPtr, const CRegex *sourceObject)
{
   mObjPtr = sourceObject->mObjPtr;
   flags = sourceObject->flags;
   pattern = sourceObject->pattern;
   errorMessage = sourceObject->errorMessage;
};

/*
** Destructor
*/
CRegex::~CRegex()
{
}

/*
** Entry method for calling object's methods
*/
qbool CRegex::methodCall(EXTCompInfo *pEci)
{
   qlong funcId = ECOgetId(pEci);

   if (funcId == cGetErrorMessageFunction) {
      getErrorMessage(pEci);
      return qtrue;
   }

   EXTfldval rtnVal;
   qbool rtnCode = qfalse;
   errorMessage = "";

   switch (funcId) {
      case cSetPatternFunction:
         rtnCode = setPattern(pEci);
         break;
      case cSetFlagsFunction:
         rtnCode = setFlags(pEci);
         break;
      case cMatchFunction:
         rtnCode = match(pEci);
         break;
      case cMatchResultsFunction:
         rtnCode = matchResults(pEci);
         break;
      case cSearchFunction:
         rtnCode = search(pEci);
         break;
      case cReplaceFunction:
         rtnCode = replace(pEci);
         break;
      case cSplitFunction:
         rtnCode = split(pEci);
         break;
   }

   rtnVal.setBool((rtnCode == qtrue) ? preBoolTrue : preBoolFalse);
   ECOaddParam(pEci, &rtnVal);
   return rtnCode;
}

/*
** Returns the error message generated in the last function called.
*/
void CRegex::getErrorMessage(EXTCompInfo *pEci)
{
   EXTfldval result;
   stringToEXTfldval(errorMessage, result);
   ECOaddParam(pEci, &result);
}

/*
** Set the pattern of the regex object.
*/
qbool CRegex::setPattern(EXTCompInfo *pEci)
{
   if (!getStringFromEXTCompInfo(pEci, 1, pattern)) {
      errorMessage = "Incorrect number of parameters.";
      return qfalse;
   }
   return qtrue;
}

/*
** Set the flags of the regex object.
*/
qbool CRegex::setFlags(EXTCompInfo *pEci)
{
   if (!getIntFromEXTCompInfo(pEci, 1, flags)) {
      errorMessage = "Incorrect number of parameters.";
      return qfalse;
   }
   return qtrue;
}

/*
** Calls the regex_match algorithm
*/
qbool CRegex::match(EXTCompInfo *pEci)
{
   std::string str;
   std::regex rgx;

   if (!getStringFromEXTCompInfo(pEci, 1, str)) {
      errorMessage = "Incorrect number of parameters.";
      return qfalse;
   }

   EXTParamInfo *param = ECOfindParamNum(pEci, 2);
   if (!param) {
      errorMessage = "Incorrect number of parameters.";
      return qfalse;
   }

   std::regex::flag_type flgs = std::regex::ECMAScript;
   if (flags & kRegexFlagBasic)
      flgs |= std::regex::basic;
   if (flags & kRegexFlagExtended)
      flgs |= std::regex::extended;
   if (flags & kRegexFlagIcase)
      flgs |= std::regex::icase;

   try {
      rgx.assign(pattern, flgs);
   }
   catch (const std::regex_error &ex) {
      errorMessage = ex.what();
      return qfalse;
   }

   bool rc = std::regex_match(str, rgx);

   EXTfldval returnField(reinterpret_cast<qfldval>(param->mData));
   boolToEXTfldval(rc, returnField);
   ECOsetParameterChanged(pEci, 2);
   return qtrue;
}

/*
** Calls the regex_match algorithm
*/
qbool CRegex::matchResults(EXTCompInfo *pEci)
{
   std::string str;
   std::regex rgx;
   std::smatch mtch;

   if (!getStringFromEXTCompInfo(pEci, 1, str)) {
      errorMessage = "Incorrect number of parameters.";
      return qfalse;
   }

   EXTParamInfo *paramRet = ECOfindParamNum(pEci, 2);
   if (!paramRet) {
      errorMessage = "Incorrect number of parameters.";
      return qfalse;
   }

   std::unique_ptr<EXTqlist> retList(getListFromEXTCompInfo(pEci, 3, false));
   if (!retList) {
      errorMessage = "It was not possible to access the parameter number 3 or it is not a list.";
      return qfalse;
   }

   retList->clear(listVlen);
   addCharacterColToEXTqlist(retList.get(), maxcharlen, "expression");

   try {
      rgx.assign(pattern, buildFlagType());
   }
   catch (const std::regex_error &ex) {
      errorMessage = ex.what();
      return qfalse;
   }

   bool rc = std::regex_match(str, mtch, rgx);
   if (rc) {
      for (size_t i = 0; i < mtch.size(); ++i) {
         qlong lineNumber = retList->insertRow();
         stringToEXTqlist(lineNumber, 1, mtch[i].str(), retList.get());
      }
   }

   ECOsetParameterChanged(pEci, 3);

   EXTfldval returnField(reinterpret_cast<qfldval>(paramRet->mData));
   boolToEXTfldval(rc, returnField);
   ECOsetParameterChanged(pEci, 2);
   return qtrue;
}

/*
** Calls the regex_search algorithm
*/
qbool CRegex::search(EXTCompInfo *pEci)
{
   std::string str;
   std::regex rgx;
   std::smatch mtch;

   if (!getStringFromEXTCompInfo(pEci, 1, str)) {
      errorMessage = "Incorrect number of parameters.";
      return qfalse;
   }

   std::unique_ptr<EXTqlist> retList(getListFromEXTCompInfo(pEci, 2, false));
   if (!retList) {
      errorMessage = "It was not possible to access the parameter number 2 or it is not a list.";
      return qfalse;
   }

   retList->clear(listVlen);
   addCharacterColToEXTqlist(retList.get(), maxcharlen, "expression");
   addIntegerColToEXTqlist(retList.get(), "position");
   //retList.addCol(fftNumber, dpFsinteger, 0, &colNamePosition);

   try {
      rgx.assign(pattern, buildFlagType());
   }
   catch (const std::regex_error &ex) {
      errorMessage = ex.what();
      return qfalse;
   }

   int pos = 0;
   while (std::regex_search(str, mtch, rgx)) {
      qlong lineNumber = retList->insertRow();

      stringToEXTqlist(lineNumber, 1, mtch[0].str(), retList.get());
      pos += static_cast<int>(mtch.prefix().length());
      intToEXTqlist(lineNumber, 2, pos + 1, retList.get());

      pos += static_cast<int>(mtch[0].length());
      str = mtch.suffix();
   }

   ECOsetParameterChanged(pEci, 2);
   return qtrue;
}

/*
** Calls the regex_replace algorithm
*/
qbool CRegex::replace(EXTCompInfo *pEci)
{
   std::string sourceStr;
   std::string replacementStr;
   std::regex rgx;

   if (!getStringFromEXTCompInfo(pEci, 1, sourceStr)) {
      errorMessage = "Incorrect number of parameters.";
      return qfalse;
   }

   if (!getStringFromEXTCompInfo(pEci, 2, replacementStr)) {
      errorMessage = "Incorrect number of parameters.";
      return qfalse;
   }

   EXTParamInfo *paramRetField = ECOfindParamNum(pEci, 3);
   if (!paramRetField) {
      errorMessage = "Incorrect number of parameters.";
      return qfalse;
   }

   try {
      rgx.assign(pattern, buildFlagType());
   }
   catch (const std::regex_error &ex) {
      errorMessage = ex.what();
      return qfalse;
   }

   std::string destinationStr = std::regex_replace(sourceStr, rgx, replacementStr);

   EXTfldval retField(reinterpret_cast<qfldval>(paramRetField->mData));
   stringToEXTfldval(destinationStr, retField);
   ECOsetParameterChanged(pEci, 3);
   return qtrue;
}

/*
** Splits a string using the regex_token_iterator
*/
qbool CRegex::split(EXTCompInfo *pEci)
{
   std::string str;
   std::regex rgx;

   if (!getStringFromEXTCompInfo(pEci, 1, str)) {
      errorMessage = "Incorrect number of parameters.";
      return qfalse;
   }

   std::unique_ptr<EXTqlist> retList(getListFromEXTCompInfo(pEci, 2, false));
   if (!retList) {
      errorMessage = "It was not possible to access the parameter number 2 or it is not a list.";
      return qfalse;
   }

   retList->clear(listVlen);
   addCharacterColToEXTqlist(retList.get(), maxcharlen, "item");

   try {
      rgx.assign(pattern, buildFlagType());
   }
   catch (const std::regex_error &ex) {
      errorMessage = ex.what();
      return qfalse;
   }

   std::sregex_token_iterator it(str.begin(), str.end(), rgx, -1);
   std::sregex_token_iterator end;
   EXTfldval column;

   while (it != end) {
      qlong lineNumber = retList->insertRow();
      stringToEXTqlist(lineNumber, 1, it->str(), retList.get());
      ++it;
   }

   ECOsetParameterChanged(pEci, 2);
   return qtrue;
}

/*
** Calculates the flag's value that will be used as a parameter when calling funcions
*/
std::regex::flag_type CRegex::buildFlagType()
{
   std::regex::flag_type flgs = std::regex::ECMAScript;

   if (flags & kRegexFlagBasic)
      flgs |= std::regex::basic;
   if (flags & kRegexFlagExtended)
      flgs |= std::regex::extended;
   if (flags & kRegexFlagIcase)
      flgs |= std::regex::icase;

   return flgs;
}
