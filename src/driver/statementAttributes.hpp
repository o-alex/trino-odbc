#pragma once

#include "../util/windowsLean.hpp"
#include <sql.h>
#include <sqlext.h>

#include <string>

// What SQLSetStmtAttr does with an integer-valued statement attribute.
struct StatementAttrDecision {
    // False: refuse with sqlState and message, nothing changes.
    bool accepted = false;
    // True when the driver keeps a different value than requested (01S02).
    bool substituted = false;
    std::string sqlState;
    std::string message;
};

// Decides an integer-valued attribute the driver supports only at one value,
// such as SQL_ATTR_ROW_ARRAY_SIZE (one row per fetch) or
// SQL_ATTR_CURSOR_TYPE (forward-only). Pointer-valued attributes and the
// driver's own attributes are not handled here.
StatementAttrDecision decideStatementAttribute(SQLINTEGER attribute,
                                               SQLULEN requested);

// The value SQLGetStmtAttr reports for an attribute decided above. Returns
// false for an attribute this module does not own.
bool fixedStatementAttribute(SQLINTEGER attribute, SQLULEN& value);
