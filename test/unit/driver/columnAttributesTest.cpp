#include "gtest/gtest.h"
#include <string>
#include <vector>

#include "../../../src/driver/columnAttributes.hpp"

namespace {

DescriptorField varcharColumn() {
  DescriptorField column;
  column.columnName       = "customer_id";
  column.trinoRawTypeName = "varchar";
  column.odbcDataType     = SQL_VARCHAR;
  column.octetLength      = SQL_NO_TOTAL;
  column.nullable         = SQL_NULLABLE;
  return column;
}

DescriptorField decimalColumn() {
  DescriptorField column;
  column.columnName       = "balance";
  column.trinoRawTypeName = "decimal";
  column.odbcDataType     = SQL_DECIMAL;
  column.precision        = 10;
  column.scale            = 2;
  column.numPrecRadix     = 10;
  column.isUnsigned       = false;
  return column;
}

ColumnAttributeValue ask(const DescriptorField& column, SQLUSMALLINT field) {
  ColumnAttributeValue value;
  EXPECT_TRUE(getColumnAttribute(column, field, 4, value)) << "field " << field;
  return value;
}

} // namespace

// Every identifier SQLColAttribute defines is answered, so no caller gets an
// SQL_ERROR without a diagnostic record. Qlik Sense stopped at 9.
TEST(ColumnAttributesTest, AnswersEveryDefinedIdentifier) {
  std::vector<SQLUSMALLINT> fields = {
      SQL_COLUMN_COUNT,
      SQL_COLUMN_NAME,
      SQL_COLUMN_LENGTH,
      SQL_COLUMN_PRECISION,
      SQL_COLUMN_SCALE,
      SQL_COLUMN_NULLABLE,
      SQL_DESC_AUTO_UNIQUE_VALUE,
      SQL_DESC_BASE_COLUMN_NAME,
      SQL_DESC_BASE_TABLE_NAME,
      SQL_DESC_CASE_SENSITIVE,
      SQL_DESC_CATALOG_NAME,
      SQL_DESC_CONCISE_TYPE,
      SQL_DESC_COUNT,
      SQL_DESC_DATETIME_INTERVAL_CODE,
      SQL_DESC_DISPLAY_SIZE,
      SQL_DESC_FIXED_PREC_SCALE,
      SQL_DESC_LABEL,
      SQL_DESC_LENGTH,
      SQL_DESC_LITERAL_PREFIX,
      SQL_DESC_LITERAL_SUFFIX,
      SQL_DESC_LOCAL_TYPE_NAME,
      SQL_DESC_NAME,
      SQL_DESC_NULLABLE,
      SQL_DESC_NUM_PREC_RADIX,
      SQL_DESC_OCTET_LENGTH,
      SQL_DESC_PRECISION,
      SQL_DESC_SCALE,
      SQL_DESC_SCHEMA_NAME,
      SQL_DESC_SEARCHABLE,
      SQL_DESC_TABLE_NAME,
      SQL_DESC_TYPE,
      SQL_DESC_TYPE_NAME,
      SQL_DESC_UNNAMED,
      SQL_DESC_UNSIGNED,
      SQL_DESC_UPDATABLE,
  };
  for (SQLUSMALLINT field : fields) {
    ask(varcharColumn(), field);
  }
}

TEST(ColumnAttributesTest, RejectsUnknownIdentifier) {
  ColumnAttributeValue value;
  EXPECT_FALSE(getColumnAttribute(varcharColumn(), 9999, 4, value));
}

TEST(ColumnAttributesTest, FixedPrecScaleIsFalse) {
  EXPECT_EQ(ask(decimalColumn(), SQL_DESC_FIXED_PREC_SCALE).number, SQL_FALSE);
}

TEST(ColumnAttributesTest, NoTotalStaysNegative) {
  EXPECT_EQ(ask(varcharColumn(), SQL_DESC_OCTET_LENGTH).number,
            static_cast<SQLLEN>(SQL_NO_TOTAL));
}

TEST(ColumnAttributesTest, NamesAreText) {
  ColumnAttributeValue label = ask(varcharColumn(), SQL_DESC_LABEL);
  EXPECT_TRUE(label.isText);
  EXPECT_EQ(label.text, "customer_id");

  ColumnAttributeValue table = ask(varcharColumn(), SQL_DESC_TABLE_NAME);
  EXPECT_TRUE(table.isText);
  EXPECT_EQ(table.text, "");

  EXPECT_EQ(ask(decimalColumn(), SQL_DESC_TYPE_NAME).text, "decimal");
}

TEST(ColumnAttributesTest, NamedColumnIsNamed) {
  EXPECT_EQ(ask(varcharColumn(), SQL_DESC_UNNAMED).number, SQL_NAMED);
}

TEST(ColumnAttributesTest, DisplaySize) {
  EXPECT_EQ(ask(decimalColumn(), SQL_DESC_DISPLAY_SIZE).number, 12);
  EXPECT_EQ(ask(varcharColumn(), SQL_DESC_DISPLAY_SIZE).number,
            static_cast<SQLLEN>(SQL_NO_TOTAL));
}

TEST(ColumnAttributesTest, ReadOnlyAndNotAutoIncrement) {
  EXPECT_EQ(ask(decimalColumn(), SQL_DESC_UPDATABLE).number, SQL_ATTR_READONLY);
  EXPECT_EQ(ask(decimalColumn(), SQL_DESC_AUTO_UNIQUE_VALUE).number, SQL_FALSE);
}

TEST(ColumnAttributesTest, Count) {
  EXPECT_EQ(ask(decimalColumn(), SQL_DESC_COUNT).number, 4);
}
