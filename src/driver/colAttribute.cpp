#include "../util/windowsLean.hpp"
#include <sql.h>
#include <sqlext.h>

#include <algorithm>
#include <cstring>
#include <string>

#include "../util/writeLog.hpp"
#include "columnAttributes.hpp"
#include "handles/statementHandle.hpp"

#pragma warning(push)
/*
The CharacterAttributePtr and NumericAttributePtr fields may
be unused if they aren't relevant to the requested attribute/column.
This is a documented expectation for these out parameters, so we'll
disable the warning about returning uninitialized memory in an out
parameter.
https://learn.microsoft.com/en-us/sql/odbc/reference/syntax/sqlcolattribute-function
*/
#pragma warning(disable : 6101)

/*
 The signature of this function differs between 64-bit and 32-bit
 targets. For 32-bit, NumericAttributePtr is a SQLPOINTER, but for
 64-bit, its a SQLLEN*.
 */
#if defined(_WIN64)
SQLRETURN SQL_API SQLColAttribute(SQLHSTMT StatementHandle,
                                  SQLUSMALLINT ColumnNumber,
                                  SQLUSMALLINT FieldIdentifier,
                                  _Out_writes_bytes_opt_(BufferLength)
                                      SQLPOINTER CharacterAttributePtr,
                                  SQLSMALLINT BufferLength,
                                  _Out_opt_ SQLSMALLINT* StringLengthPtr,
                                  _Out_opt_ SQLLEN* NumericAttributePtr) {
#else
SQLRETURN SQL_API SQLColAttribute(SQLHSTMT StatementHandle,
                                  SQLUSMALLINT ColumnNumber,
                                  SQLUSMALLINT FieldIdentifier,
                                  _Out_writes_bytes_opt_(BufferLength)
                                      SQLPOINTER CharacterAttributePtr,
                                  SQLSMALLINT BufferLength,
                                  _Out_opt_ SQLSMALLINT* StringLengthPtr,
                                  _Out_opt_ SQLPOINTER NumericAttributePtr) {
#endif
#pragma warning(pop)
  WriteLog(LL_TRACE,
           "Entering SQLColAttribute, column " + std::to_string(ColumnNumber) +
               ", field " + std::to_string(FieldIdentifier));
  Statement* statement = reinterpret_cast<Statement*>(StatementHandle);

  Descriptor* ird            = statement->impRowDesc;
  DescriptorField columnInfo = ird->getField(ColumnNumber);
  // Slot 0 of the descriptor is the bookmark column.
  SQLSMALLINT columnCount = std::max<SQLSMALLINT>(ird->getFieldCount() - 1, 0);

  ColumnAttributeValue value;
  if (!getColumnAttribute(columnInfo, FieldIdentifier, columnCount, value)) {
    std::string errorMessage =
        "Unknown FieldIdentifier to SQLColAttribute with id: " +
        std::to_string(FieldIdentifier);
    WriteLog(LL_ERROR, "  ERROR: " + errorMessage);
    // HY091 = Invalid Descriptor Field Identifier.
    statement->setError(ErrorInfo(errorMessage, "HY091"));
    return SQL_ERROR;
  }

  if (!value.isText) {
    // SQLLEN is the pointer's width on both targets, so a negative value such
    // as SQL_NO_TOTAL reaches 64-bit callers sign-extended.
    if (NumericAttributePtr) {
      *reinterpret_cast<SQLLEN*>(NumericAttributePtr) = value.number;
    }
    return SQL_SUCCESS;
  }

  if (StringLengthPtr) {
    *StringLengthPtr = static_cast<SQLSMALLINT>(value.text.length());
  }
  if (CharacterAttributePtr && BufferLength > 0) {
    size_t copied =
        std::min(value.text.length(), static_cast<size_t>(BufferLength - 1));
    char* destination = reinterpret_cast<char*>(CharacterAttributePtr);
    std::memcpy(destination, value.text.data(), copied);
    destination[copied] = '\0';
    if (copied < value.text.length()) {
      statement->setError(ErrorInfo("String data, right truncated", "01004"));
      return SQL_SUCCESS_WITH_INFO;
    }
  }
  return SQL_SUCCESS;
}
