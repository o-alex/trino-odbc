#include "columnAttributes.hpp"

namespace {

bool isCharType(SQLSMALLINT odbcType) {
  switch (odbcType) {
    case SQL_CHAR:
    case SQL_VARCHAR:
    case SQL_LONGVARCHAR:
    case SQL_WCHAR:
    case SQL_WVARCHAR:
    case SQL_WLONGVARCHAR:
      return true;
    default:
      return false;
  }
}

// Characters needed to show the widest value, per the ODBC "Display Size"
// appendix. Time and timestamp allow Trino's maximum of 12 fractional digits,
// since the descriptor does not keep the column's own precision.
SQLLEN displaySize(const DescriptorField& column) {
  switch (column.odbcDataType) {
    case SQL_BIT:
      return 1;
    case SQL_TINYINT:
      return 4;
    case SQL_SMALLINT:
      return 6;
    case SQL_INTEGER:
      return 11;
    case SQL_BIGINT:
      return 20;
    case SQL_REAL:
      return 14;
    case SQL_FLOAT:
    case SQL_DOUBLE:
      return 24;
    case SQL_DECIMAL:
    case SQL_NUMERIC:
      return column.precision + 2;
    case SQL_TYPE_DATE:
      return 10;
    case SQL_TYPE_TIME:
      return 8 + 1 + 12;
    case SQL_TYPE_TIMESTAMP:
      return 19 + 1 + 12;
    case SQL_GUID:
      return 36;
    default:
      if (isCharType(column.odbcDataType) && column.length > 0) {
        return column.length;
      }
      return SQL_NO_TOTAL;
  }
}

SQLSMALLINT verboseType(SQLSMALLINT conciseType) {
  switch (conciseType) {
    case SQL_TYPE_DATE:
    case SQL_TYPE_TIME:
    case SQL_TYPE_TIMESTAMP:
      return SQL_DATETIME;
    default:
      return conciseType;
  }
}

SQLSMALLINT datetimeIntervalCode(SQLSMALLINT conciseType) {
  switch (conciseType) {
    case SQL_TYPE_DATE:
      return SQL_CODE_DATE;
    case SQL_TYPE_TIME:
      return SQL_CODE_TIME;
    case SQL_TYPE_TIMESTAMP:
      return SQL_CODE_TIMESTAMP;
    default:
      return 0;
  }
}

} // namespace

bool getColumnAttribute(const DescriptorField& column,
                        SQLUSMALLINT fieldIdentifier,
                        SQLSMALLINT columnCount,
                        ColumnAttributeValue& out) {
  const bool isChar = isCharType(column.odbcDataType);
  out               = ColumnAttributeValue();

  // Several ODBC 2.x SQL_COLUMN_* identifiers share their number with an
  // SQL_DESC_* one (SQL_COLUMN_TYPE is SQL_DESC_CONCISE_TYPE, for example),
  // so each number appears once, under the 3.x name where one exists.
  switch (fieldIdentifier) {
    case SQL_COLUMN_COUNT:
    case SQL_DESC_COUNT:
      out.number = columnCount;
      return true;

    case SQL_COLUMN_NAME:
    case SQL_DESC_NAME:
    case SQL_DESC_LABEL:
    case SQL_DESC_BASE_COLUMN_NAME:
      out.isText = true;
      out.text   = column.columnName;
      return true;

    case SQL_DESC_TYPE_NAME:
    case SQL_DESC_LOCAL_TYPE_NAME:
      out.isText = true;
      out.text   = column.trinoRawTypeName;
      return true;

    // Trino does not say which table a result column came from.
    case SQL_DESC_TABLE_NAME:
    case SQL_DESC_BASE_TABLE_NAME:
    case SQL_DESC_SCHEMA_NAME:
    case SQL_DESC_CATALOG_NAME:
      out.isText = true;
      return true;

    case SQL_DESC_LITERAL_PREFIX:
    case SQL_DESC_LITERAL_SUFFIX:
      out.isText = true;
      out.text   = isChar ? "'" : "";
      return true;

    case SQL_DESC_CONCISE_TYPE:
      out.number = column.odbcDataType;
      return true;
    case SQL_DESC_TYPE:
      out.number = verboseType(column.odbcDataType);
      return true;
    case SQL_DESC_DATETIME_INTERVAL_CODE:
      out.number = datetimeIntervalCode(column.odbcDataType);
      return true;

    // ODBC 2.x SQL_COLUMN_LENGTH is the transfer octet length.
    case SQL_COLUMN_LENGTH:
    case SQL_DESC_OCTET_LENGTH:
      out.number = column.octetLength;
      return true;
    case SQL_DESC_LENGTH:
      out.number = column.length;
      return true;
    case SQL_COLUMN_PRECISION:
    case SQL_DESC_PRECISION:
      out.number = column.precision;
      return true;
    case SQL_COLUMN_SCALE:
    case SQL_DESC_SCALE:
      out.number = column.scale;
      return true;
    case SQL_DESC_NUM_PREC_RADIX:
      out.number = column.numPrecRadix;
      return true;
    case SQL_DESC_DISPLAY_SIZE:
      out.number = displaySize(column);
      return true;

    case SQL_COLUMN_NULLABLE:
    case SQL_DESC_NULLABLE:
      out.number = column.nullable;
      return true;
    case SQL_DESC_UNNAMED:
      out.number = column.named ? SQL_NAMED : SQL_UNNAMED;
      return true;
    case SQL_DESC_UNSIGNED:
      out.number = column.isUnsigned ? SQL_TRUE : SQL_FALSE;
      return true;
    case SQL_DESC_FIXED_PREC_SCALE:
    case SQL_DESC_AUTO_UNIQUE_VALUE:
      out.number = SQL_FALSE;
      return true;
    case SQL_DESC_UPDATABLE:
      out.number = SQL_ATTR_READONLY;
      return true;
    case SQL_DESC_CASE_SENSITIVE:
      out.number = isChar ? SQL_TRUE : SQL_FALSE;
      return true;
    case SQL_DESC_SEARCHABLE:
      out.number = isChar ? SQL_PRED_SEARCHABLE : SQL_PRED_BASIC;
      return true;

    default:
      return false;
  }
}
