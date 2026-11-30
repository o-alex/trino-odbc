#include "../util/windowsLean.hpp"
#include <sql.h>
#include <sqlext.h>

#include "../util/writeLog.hpp"
#include "constants/statementAttrs.hpp"
#include "handles/statementHandle.hpp"
#include "statementAttributes.hpp"

SQLRETURN SQL_API SQLGetStmtAttr(SQLHSTMT StatementHandle,
                                 SQLINTEGER Attribute,
                                 _Out_writes_opt_(_Inexpressible_(BufferLength))
                                     SQLPOINTER Value,
                                 SQLINTEGER BufferLength,
                                 _Out_opt_ SQLINTEGER* StringLength) {
  WriteLog(LL_TRACE, "Entering SQLGetStmtAttr");
  if (!StatementHandle) {
    WriteLog(LL_ERROR, "  ERROR: Invalid statement handle");
    if (Value) {
      Value = nullptr;
    }
    if (StringLength) {
      StringLength = 0;
    }
    return SQL_INVALID_HANDLE;
  }

  Statement* statement = reinterpret_cast<Statement*>(StatementHandle);

  switch (Attribute) {
    case SQL_ATTR_ROW_NUMBER: { // 14
      // ODBC row numbers start at 1, and 0 means no current row. The fetched
      // position is 0-based and -1 before the first fetch.
      if (Value) {
        *reinterpret_cast<SQLULEN*>(Value) =
            static_cast<SQLULEN>(statement->getFetchedPosition() + 1);
      }
      if (StringLength) {
        *StringLength = sizeof(SQLULEN*);
      }
      break;
    }
    case SQL_ATTR_APP_ROW_DESC: { // 10010
      if (Value) {
        *reinterpret_cast<SQLPOINTER*>(Value) = statement->appRowDesc;
      }
      if (StringLength) {
        *StringLength = sizeof(SQLPOINTER*);
      }
      break;
    }
    case SQL_ATTR_APP_PARAM_DESC: { // 10011
      if (Value) {
        *reinterpret_cast<SQLPOINTER*>(Value) = statement->appParamDesc;
      }
      if (StringLength) {
        *StringLength = sizeof(SQLPOINTER*);
      }
      break;
    }
    case SQL_ATTR_IMP_ROW_DESC: { // 10012
      if (Value) {
        *reinterpret_cast<SQLPOINTER*>(Value) = statement->impRowDesc;
      }
      if (StringLength) {
        *StringLength = sizeof(SQLPOINTER*);
      }
      break;
    }
    case SQL_ATTR_IMP_PARAM_DESC: { // 10013
      if (Value) {
        *reinterpret_cast<SQLPOINTER*>(Value) = statement->impParamDesc;
      }
      if (StringLength) {
        *StringLength = sizeof(SQLPOINTER*);
      }
      break;
    }
    case SQL_ATTR_RAW_STATEMENT_HANDLE: { // 1001
      // Driver defined - get raw statement handle, no ODBC proxy.
      if (Value) {
        *reinterpret_cast<SQLPOINTER*>(Value) = StatementHandle;
      }
      if (StringLength) {
        *StringLength = sizeof(SQLPOINTER*);
      }
      break;
    }
    case SQL_ATTR_ROWS_FETCHED_PTR: { // 26
      if (Value) {
        *reinterpret_cast<SQLULEN**>(Value) =
            statement->impRowDesc->Field_RowsProcessedPtr;
      }
      break;
    }
    case SQL_ATTR_ROW_STATUS_PTR: { // 25
      if (Value) {
        *reinterpret_cast<SQLUSMALLINT**>(Value) =
            statement->impRowDesc->Field_ArrayStatusPtr;
      }
      break;
    }
    case SQL_ATTR_ROW_BIND_OFFSET_PTR: { // 23
      if (Value) {
        *reinterpret_cast<SQLLEN**>(Value) = nullptr;
      }
      break;
    }
    case SQL_ATTR_ROW_BIND_TYPE: { // 5
      if (Value) {
        *reinterpret_cast<SQLULEN*>(Value) =
            statement->appRowDesc->Field_BindType;
      }
      break;
    }
    default: {
      SQLULEN fixedValue = 0;
      if (fixedStatementAttribute(Attribute, fixedValue)) {
        if (Value) {
          *reinterpret_cast<SQLULEN*>(Value) = fixedValue;
        }
        break;
      }
      WriteLog(LL_ERROR,
               "  ERROR: Unsupported attribute: " + std::to_string(Attribute));
      if (Value) {
        memset(Value, 0, BufferLength);
      }
      if (StringLength) {
        *StringLength = 0;
      }
      ErrorInfo errorInfo("Unknown Statement Attribute", "HY092");
      statement->setError(errorInfo);
      return SQL_ERROR;
    }
  }
  WriteLog(LL_TRACE,
           "  Finished getting attribute: " + std::to_string(Attribute));
  return SQL_SUCCESS;
}
