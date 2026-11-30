#include "statementAttributes.hpp"

#include <unordered_map>

namespace {

// The only value the driver supports for each attribute. Requests for
// another value are not errors: ODBC lets a driver keep its own value and
// return 01S02, and clients read the attribute back to see what applies.
const std::unordered_map<SQLINTEGER, SQLULEN> SUPPORTED_VALUES = {
    {SQL_ATTR_QUERY_TIMEOUT, 0},
    {SQL_ATTR_MAX_ROWS, 0},
    {SQL_ATTR_NOSCAN, SQL_NOSCAN_OFF},
    {SQL_ATTR_MAX_LENGTH, 0},
    {SQL_ATTR_ASYNC_ENABLE, SQL_ASYNC_ENABLE_OFF},
    {SQL_ATTR_CURSOR_TYPE, SQL_CURSOR_FORWARD_ONLY},
    {SQL_ATTR_CONCURRENCY, SQL_CONCUR_READ_ONLY},
    {SQL_ATTR_KEYSET_SIZE, 0},
    {SQL_ATTR_SIMULATE_CURSOR, SQL_SC_NON_UNIQUE},
    {SQL_ATTR_RETRIEVE_DATA, SQL_RD_ON},
    {SQL_ATTR_CURSOR_SCROLLABLE, SQL_NONSCROLLABLE},
    {SQL_ATTR_CURSOR_SENSITIVITY, SQL_INSENSITIVE},
    {SQL_ATTR_ENABLE_AUTO_IPD, SQL_FALSE},
    {SQL_ATTR_METADATA_ID, SQL_FALSE},
    {SQL_ATTR_ROW_ARRAY_SIZE, 1},
    {SQL_ATTR_PARAMSET_SIZE, 1},
};

} // namespace

StatementAttrDecision decideStatementAttribute(SQLINTEGER attribute,
                                               SQLULEN requested) {
  StatementAttrDecision decision;

  // Row-wise and column-wise binding place a single row identically, and
  // the driver fetches one row at a time.
  if (attribute == SQL_ATTR_ROW_BIND_TYPE) {
    decision.accepted = true;
    return decision;
  }

  // Bookmarks change the result set's column numbering, so pretending to
  // accept them would misplace every column.
  if (attribute == SQL_ATTR_USE_BOOKMARKS) {
    if (requested == SQL_UB_OFF) {
      decision.accepted = true;
    } else {
      decision.sqlState = "HYC00";
      decision.message  = "Bookmarks are not supported";
    }
    return decision;
  }

  auto supported = SUPPORTED_VALUES.find(attribute);
  if (supported == SUPPORTED_VALUES.end()) {
    decision.sqlState = "HY092";
    decision.message =
        "Unsupported statement attribute: " + std::to_string(attribute);
    return decision;
  }

  decision.accepted = true;
  if (requested != supported->second) {
    decision.substituted = true;
    decision.sqlState    = "01S02";
    decision.message     = "Option value changed: statement attribute " +
                       std::to_string(attribute) + " requested " +
                       std::to_string(requested) + ", using " +
                       std::to_string(supported->second);
  }
  return decision;
}

bool fixedStatementAttribute(SQLINTEGER attribute, SQLULEN& value) {
  auto supported = SUPPORTED_VALUES.find(attribute);
  if (supported == SUPPORTED_VALUES.end()) {
    return false;
  }
  value = supported->second;
  return true;
}
