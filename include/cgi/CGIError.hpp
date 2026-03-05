#ifndef CGI_ERROR_H_
#define CGI_ERROR_H_

namespace cgi
{
  enum class CGIErrorCode
  {
    kNone,
    kScriptNotFoundError,
    kScriptIsSymlinkError,
    kScriptMissingPermissionsError,
    kForkError,
    kRedirectionError,
    kScriptExecveError,
    kSocketPairError,
    kScriptTimeOutError,
  };
}

#endif  // CGI_ERROR_H_
