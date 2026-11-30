#include "../util/windowsLean.hpp"
#include <sql.h>
#include <sqlext.h>

#include <string>

#include "../util/writeLog.hpp"
#include "handles/statementHandle.hpp"

// The cursor is forward-only, so SQL_FETCH_NEXT is the only orientation.
SQLRETURN SQL_API SQLFetchScroll(SQLHSTMT StatementHandle,
                                 SQLSMALLINT FetchOrientation,
                                 SQLLEN FetchOffset) {
  WriteLog(LL_TRACE,
           "Entering SQLFetchScroll, orientation " +
               std::to_string(FetchOrientation));
  if (!StatementHandle) {
    return SQL_INVALID_HANDLE;
  }
  if (FetchOrientation != SQL_FETCH_NEXT) {
    std::string message = "Fetch orientation " +
                          std::to_string(FetchOrientation) +
                          " is not supported on a forward-only cursor";
    WriteLog(LL_ERROR, "  ERROR: " + message);
    reinterpret_cast<Statement*>(StatementHandle)
        ->setError(ErrorInfo(message, "HY106"));
    return SQL_ERROR;
  }
  return SQLFetch(StatementHandle);
}
