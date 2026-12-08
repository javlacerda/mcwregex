/*
** MCWRegex - Omnis / Regex Integration
** DLL Entry point
*/

#include "MCWRegex.h"
#include "Utils.h"
#include <memory>
#include <vector>
#include <locale>

const qshort VERSION_MAJOR = 1;
const qshort VERSION_MINOR = 7;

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
** Conversion between Omnis characters (UTF-32) and std::wstring.
** wchar_t is UTF-16 on Windows and UTF-32 on Linux/macOS.
*/
static std::wstring qcharToWString(const qchar *text, qlong len)
{
   std::wstring result;
   result.reserve(len);

   for (qlong i = 0; i < len; ++i) {
      qchar ch = text[i];
      if (sizeof(wchar_t) == 2 && ch > 0xFFFF) {
         ch -= 0x10000;
         result.push_back(static_cast<wchar_t>(0xD800 + (ch >> 10)));
         result.push_back(static_cast<wchar_t>(0xDC00 + (ch & 0x3FF)));
      }
      else
         result.push_back(static_cast<wchar_t>(ch));
   }
   return result;
}

static std::vector<qchar> wstringToQchar(const std::wstring &text)
{
   std::vector<qchar> result;
   result.reserve(text.size());

   for (size_t i = 0; i < text.size(); ++i) {
      qchar ch = static_cast<qchar>(text[i]);
      if (sizeof(wchar_t) == 2 && ch >= 0xD800 && ch <= 0xDBFF && i + 1 < text.size()) {
         qchar low = static_cast<qchar>(text[i + 1]);
         if (low >= 0xDC00 && low <= 0xDFFF) {
            ch = 0x10000 + ((ch - 0xD800) << 10) + (low - 0xDC00);
            ++i;
         }
      }
      result.push_back(ch);
   }
   return result;
}

static void wstringToEXTfldval(const std::wstring &text, EXTfldval &result)
{
   std::vector<qchar> chars = wstringToQchar(text);
   result.setChar(chars.data(), static_cast<qlong>(chars.size()));
}

static void wstringToEXTqlist(qlong rowno, qshort columnno, const std::wstring &value, EXTqlist *destList)
{
   EXTfldval fldvalCol;
   destList->getColValRef(rowno, columnno, fldvalCol, qtrue);
   wstringToEXTfldval(value, fldvalCol);
}

/*
** Number of Omnis characters (code points) in a range of a std::wstring
*/
static qlong countCharacters(std::wstring::const_iterator first, std::wstring::const_iterator last)
{
   qlong count = 0;

   for (; first != last; ++first) {
      if (sizeof(wchar_t) != 2 || *first < 0xDC00 || *first > 0xDFFF)
         ++count;
   }
   return count;
}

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
            CRegex *regex = reinterpret_cast<CRegex *>(ECOfindNVObject(eci->mOmnisInstance, lParam));
            if (regex == nullptr) {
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
            else
               destObj->setObject(reinterpret_cast<qobjinst>(copyInfo->mDestinationObject), srcObject);
         }
         break;
      }

      case ECM_GETMETHODNAME:
         if (eci->mCompId == cObject_Regex)
            return ECOreturnMethods(gInstLib, eci, &oRegexFunctions[0], cFunctionsCount);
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
   flags(0),
   regexValid(false),
   mObjPtr(pObjPtr)
{
   compile();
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
   mObjPtr = pObjPtr;
   flags = sourceObject->flags;
   pattern = sourceObject->pattern;
   regex = sourceObject->regex;
   regexValid = sourceObject->regexValid;
   compileError = sourceObject->compileError;
   errorMessage = sourceObject->errorMessage;
}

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

   // std::regex can throw while matching (e.g. error_complexity, error_stack), not only while compiling
   try {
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
   }
   catch (const std::exception &ex) {
      errorMessage = ex.what();
      rtnCode = qfalse;
   }
   catch (...) {
      errorMessage = "Unknown error.";
      rtnCode = qfalse;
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
   std::wstring newPattern;

   if (!getStringParam(pEci, 1, newPattern))
      return qfalse;

   pattern = newPattern;
   return compile() ? qtrue : qfalse;
}

/*
** Set the flags of the regex object.
*/
qbool CRegex::setFlags(EXTCompInfo *pEci)
{
   if (!ECOfindParamNum(pEci, 1)) {
      errorMessage = "Parameter 1 (flags) is missing.";
      return qfalse;
   }

   if (!getIntFromEXTCompInfo(pEci, 1, flags)) {
      errorMessage = "Parameter 1 (flags) is NULL.";
      return qfalse;
   }

   return compile() ? qtrue : qfalse;
}

/*
** Calls the regex_match algorithm
*/
qbool CRegex::match(EXTCompInfo *pEci)
{
   std::wstring str;

   if (!getStringParam(pEci, 1, str))
      return qfalse;

   EXTParamInfo *paramRet = getReturnParam(pEci, 2);
   if (!paramRet)
      return qfalse;

   if (!checkRegex())
      return qfalse;

   bool rc = std::regex_match(str, regex);

   EXTfldval returnField(reinterpret_cast<qfldval>(paramRet->mData));
   boolToEXTfldval(rc, returnField);
   ECOsetParameterChanged(pEci, 2);
   return qtrue;
}

/*
** Calls the regex_match algorithm, returning the whole match and the sub-expressions in a list
*/
qbool CRegex::matchResults(EXTCompInfo *pEci)
{
   std::wstring str;
   std::wsmatch mtch;

   if (!getStringParam(pEci, 1, str))
      return qfalse;

   EXTParamInfo *paramRet = getReturnParam(pEci, 2);
   if (!paramRet)
      return qfalse;

   std::unique_ptr<EXTqlist> retList(getListParam(pEci, 3));
   if (!retList)
      return qfalse;

   if (!checkRegex())
      return qfalse;

   retList->clear(listVlen);
   addCharacterColToEXTqlist(retList.get(), maxcharlen, "expression");

   bool rc = std::regex_match(str, mtch, regex);
   if (rc) {
      for (size_t i = 0; i < mtch.size(); ++i) {
         qlong lineNumber = retList->insertRow();
         wstringToEXTqlist(lineNumber, 1, mtch[i].str(), retList.get());
      }
   }

   ECOsetParameterChanged(pEci, 3);

   EXTfldval returnField(reinterpret_cast<qfldval>(paramRet->mData));
   boolToEXTfldval(rc, returnField);
   ECOsetParameterChanged(pEci, 2);
   return qtrue;
}

/*
** Returns all the matches of the pattern in the string (regex_iterator), with their positions (1-based, in characters)
*/
qbool CRegex::search(EXTCompInfo *pEci)
{
   std::wstring str;

   if (!getStringParam(pEci, 1, str))
      return qfalse;

   std::unique_ptr<EXTqlist> retList(getListParam(pEci, 2));
   if (!retList)
      return qfalse;

   if (!checkRegex())
      return qfalse;

   retList->clear(listVlen);
   addCharacterColToEXTqlist(retList.get(), maxcharlen, "expression");
   addIntegerColToEXTqlist(retList.get(), "position");

   // The iterator handles empty matches and keeps the context of anchors and assertions (^, \b, lookahead)
   std::wsregex_iterator it(str.cbegin(), str.cend(), regex);
   std::wsregex_iterator end;
   std::wstring::const_iterator lastPos = str.cbegin();
   qlong charPos = 0;

   for (; it != end; ++it) {
      const std::wsmatch &mtch = *it;
      qlong lineNumber = retList->insertRow();

      charPos += countCharacters(lastPos, mtch[0].first);
      lastPos = mtch[0].first;

      wstringToEXTqlist(lineNumber, 1, mtch[0].str(), retList.get());
      intToEXTqlist(lineNumber, 2, static_cast<int32_t>(charPos + 1), retList.get());
   }

   ECOsetParameterChanged(pEci, 2);
   return qtrue;
}

/*
** Calls the regex_replace algorithm
*/
qbool CRegex::replace(EXTCompInfo *pEci)
{
   std::wstring sourceStr;
   std::wstring replacementStr;

   if (!getStringParam(pEci, 1, sourceStr))
      return qfalse;

   if (!getStringParam(pEci, 2, replacementStr))
      return qfalse;

   EXTParamInfo *paramRetField = getReturnParam(pEci, 3);
   if (!paramRetField)
      return qfalse;

   if (!checkRegex())
      return qfalse;

   std::wstring destinationStr = std::regex_replace(sourceStr, regex, replacementStr);

   EXTfldval retField(reinterpret_cast<qfldval>(paramRetField->mData));
   wstringToEXTfldval(destinationStr, retField);
   ECOsetParameterChanged(pEci, 3);
   return qtrue;
}

/*
** Splits a string using the regex_token_iterator
*/
qbool CRegex::split(EXTCompInfo *pEci)
{
   std::wstring str;

   if (!getStringParam(pEci, 1, str))
      return qfalse;

   std::unique_ptr<EXTqlist> retList(getListParam(pEci, 2));
   if (!retList)
      return qfalse;

   if (!checkRegex())
      return qfalse;

   retList->clear(listVlen);
   addCharacterColToEXTqlist(retList.get(), maxcharlen, "item");

   std::wsregex_token_iterator it(str.cbegin(), str.cend(), regex, -1);
   std::wsregex_token_iterator end;

   for (; it != end; ++it) {
      qlong lineNumber = retList->insertRow();
      wstringToEXTqlist(lineNumber, 1, it->str(), retList.get());
   }

   ECOsetParameterChanged(pEci, 2);
   return qtrue;
}

/*
** Compiles the pattern with the current flags. On error, the message is kept
** in compileError and returned by every method until a valid pattern/flags are set.
*/
bool CRegex::compile()
{
   regexValid = false;
   compileError = "";

   const int grammarFlags = kRegexFlagBasic | kRegexFlagExtended | kRegexFlagAwk | kRegexFlagGrep | kRegexFlagEgrep;
   const int allFlags = grammarFlags | kRegexFlagIcase | kRegexFlagNoSubs | kRegexFlagOptimize | kRegexFlagCollate;

   if (flags & ~allFlags) {
      compileError = "Invalid flags value: " + std::to_string(flags) + ".";
      errorMessage = compileError;
      return false;
   }

   std::regex_constants::syntax_option_type options;
   switch (flags & grammarFlags) {
      case 0:
         options = std::regex::ECMAScript;
         break;
      case kRegexFlagBasic:
         options = std::regex::basic;
         break;
      case kRegexFlagExtended:
         options = std::regex::extended;
         break;
      case kRegexFlagAwk:
         options = std::regex::awk;
         break;
      case kRegexFlagGrep:
         options = std::regex::grep;
         break;
      case kRegexFlagEgrep:
         options = std::regex::egrep;
         break;
      default:
         compileError = "Only one grammar flag (ECMAScript, Basic, Extended, Awk, Grep, EGrep) can be used.";
         errorMessage = compileError;
         return false;
   }

   if (flags & kRegexFlagIcase)
      options |= std::regex::icase;
   if (flags & kRegexFlagNoSubs)
      options |= std::regex::nosubs;
   if (flags & kRegexFlagOptimize)
      options |= std::regex::optimize;
   if (flags & kRegexFlagCollate)
      options |= std::regex::collate;

   try {
      std::wregex newRegex;
      // The user's locale makes ICase and Collate work with non-ASCII characters
      try {
         newRegex.imbue(std::locale(""));
      }
      catch (const std::runtime_error &) {
      }
      newRegex.assign(pattern, options);
      regex = std::move(newRegex);
   }
   catch (const std::regex_error &ex) {
      compileError = ex.what();
      errorMessage = compileError;
      return false;
   }

   regexValid = true;
   return true;
}

/*
** Checks if the regex was compiled successfully
*/
bool CRegex::checkRegex()
{
   if (!regexValid) {
      errorMessage = "Invalid pattern or flags: " + compileError;
      return false;
   }
   return true;
}

/*
** Reads a character parameter
*/
bool CRegex::getStringParam(EXTCompInfo *pEci, qlong paramNum, std::wstring &value)
{
   EXTParamInfo *param = ECOfindParamNum(pEci, paramNum);
   if (!param) {
      errorMessage = "Parameter " + std::to_string(paramNum) + " is missing.";
      return false;
   }

   EXTfldval paramVal(reinterpret_cast<qfldval>(param->mData));
   if (paramVal.isNull()) {
      errorMessage = "Parameter " + std::to_string(paramNum) + " is NULL.";
      return false;
   }

   qlong len = paramVal.getCharLen();
   std::unique_ptr<qchar[]> text(new qchar[len + 1]);
   qlong lenTransf = 0;
   paramVal.getChar(len, text.get(), lenTransf);

   value = qcharToWString(text.get(), lenTransf);
   return true;
}

/*
** Gets a parameter used to return a value
*/
EXTParamInfo *CRegex::getReturnParam(EXTCompInfo *pEci, qlong paramNum)
{
   EXTParamInfo *param = ECOfindParamNum(pEci, paramNum);
   if (!param)
      errorMessage = "Parameter " + std::to_string(paramNum) + " is missing.";
   return param;
}

/*
** Gets a list parameter used to return values
*/
EXTqlist *CRegex::getListParam(EXTCompInfo *pEci, qlong paramNum)
{
   EXTqlist *list = getListFromEXTCompInfo(pEci, paramNum, false);
   if (!list)
      errorMessage = "Parameter " + std::to_string(paramNum) + " is missing or is not a list.";
   return list;
}
