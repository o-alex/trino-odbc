#include "../util/windowsLean.hpp"
#include <sql.h>
#include <sqlext.h>

#include <string>

#include "../util/writeLog.hpp"
#include "handles/statementHandle.hpp"

// ODBC 2.x fetch. Like SQLFetchScroll, only SQL_FETCH_NEXT, one row per call;
// the row count and status go to the arguments instead of the statement
// attributes.
SQLRETURN SQL_API SQLExtendedFetch(SQLHSTMT hstmt,
                                   SQLUSMALLINT fFetchType,
                                   SQLLEN irow,
                                   _Out_opt_ SQLULEN* pcrow,
                                   _Out_opt_ SQLUSMALLINT* rgfRowStatus) {
  WriteLog(LL_TRACE,
           "Entering SQLExtendedFetch, fetch type " +
               std::to_string(fFetchType));
  if (!hstmt) {
    return SQL_INVALID_HANDLE;
  }
  Statement* statement = reinterpret_cast<Statement*>(hstmt);
  if (fFetchType != SQL_FETCH_NEXT) {
    std::string message = "Fetch type " + std::to_string(fFetchType) +
                          " is not supported on a forward-only cursor";
    WriteLog(LL_ERROR, "  ERROR: " + message);
    statement->setError(ErrorInfo(message, "HY106"));
    return SQL_ERROR;
  }

  SQLRETURN ret    = SQLFetch(hstmt);
  bool fetchedARow = ret == SQL_SUCCESS || ret == SQL_SUCCESS_WITH_INFO;
  if (pcrow) {
    *pcrow = fetchedARow ? 1 : 0;
  }
  if (rgfRowStatus) {
    rgfRowStatus[0] = fetchedARow ? SQL_ROW_SUCCESS : SQL_ROW_NOROW;
  }
  return ret;
}
