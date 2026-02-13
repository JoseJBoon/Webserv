#ifndef CGI_ERROR_H_
#define CGI_ERROR_H_

namespace cgi
{
  enum class CGIErrorCode
  {
    kNone,
    kScriptNotFoundError,
    kForkError,
    kScriptUnableToRunError,
    kSocketPairError,
    kScriptTimeOutError,
    kScriptError,
  };
}

#endif  // CGI_ERROR_H_
