#include "../util/windowsLean.hpp"
#include <sql.h>
#include <sqlext.h>

#include <cstdint>

#include "../trinoAPIWrapper/trinoQuery.hpp"
#include "../util/writeLog.hpp"
#include "constants/statementAttrs.hpp"
#include "handles/statementHandle.hpp"
#include "statementAttributes.hpp"

SQLRETURN SQL_API SQLSetStmtAttr(SQLHSTMT StatementHandle,
                                 SQLINTEGER Attribute,
                                 _In_reads_(_Inexpressible_(StringLength))
                                     SQLPOINTER Value,
                                 SQLINTEGER StringLength) {
  WriteLog(LL_TRACE, "Entering SQLSetStmtAttr");
  Statement* statement = reinterpret_cast<Statement*>(StatementHandle);

  WriteLog(LL_TRACE, "  Setting attribute: " + std::to_string(Attribute));
  switch (Attribute) {
    case SQL_ATTR_ROWS_FETCHED_PTR: { // 26
      SQLULEN* rowsProcessedPtr = static_cast<SQLULEN*>(Value);
      WriteLog(LL_TRACE, std::format("  Attribute value is set to {}", Value));
      Descriptor* impRowDesc             = statement->impRowDesc;
      impRowDesc->Field_RowsProcessedPtr = rowsProcessedPtr;
      return SQL_SUCCESS;
    }
    case SQL_ATTR_ROW_STATUS_PTR: { // 25
      statement->impRowDesc->Field_ArrayStatusPtr =
          static_cast<SQLUSMALLINT*>(Value);
      return SQL_SUCCESS;
    }
    case SQL_ATTR_ROW_BIND_OFFSET_PTR: { // 23
      // Fetch writes to the bound buffers without applying an offset.
      if (Value) {
        WriteLog(LL_ERROR, "  ERROR: Bind offsets are not supported");
        statement->setError(
            ErrorInfo("Row bind offsets are not supported", "HYC00"));
        return SQL_ERROR;
      }
      return SQL_SUCCESS;
    }
    case SQL_ATTR_DEFAULT_FETCH_POLL_MODE: { // 1002
      SQLINTEGER pollModeInt = *reinterpret_cast<SQLINTEGER*>(Value);
      WriteLog(LL_TRACE,
               "  Attribute value is set to " + std::to_string(pollModeInt));
      statement->fetchPollMode = static_cast<TrinoQueryPollMode>(pollModeInt);
      return SQL_SUCCESS;
    }
  }

  // Every other attribute this driver knows carries an integer in Value.
  SQLULEN requested =
      static_cast<SQLULEN>(reinterpret_cast<std::uintptr_t>(Value));
  StatementAttrDecision decision =
      decideStatementAttribute(Attribute, requested);
  if (!decision.accepted) {
    WriteLog(LL_ERROR, "  ERROR: " + decision.message);
    statement->setError(ErrorInfo(decision.message, decision.sqlState));
    return SQL_ERROR;
  }
  if (Attribute == SQL_ATTR_ROW_BIND_TYPE) {
    statement->appRowDesc->Field_BindType = static_cast<SQLUINTEGER>(requested);
  }
  if (decision.substituted) {
    WriteLog(LL_WARN, "  " + decision.message);
    statement->setError(ErrorInfo(decision.message, decision.sqlState));
    return SQL_SUCCESS_WITH_INFO;
  }
  return SQL_SUCCESS;
}
