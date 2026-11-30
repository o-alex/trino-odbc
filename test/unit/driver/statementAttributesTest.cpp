#include "gtest/gtest.h"
#include <string>

#include "../../../src/driver/statementAttributes.hpp"

TEST(StatementAttributesTest, SupportedValueIsAccepted) {
  StatementAttrDecision decision =
      decideStatementAttribute(SQL_ATTR_CURSOR_TYPE, SQL_CURSOR_FORWARD_ONLY);
  EXPECT_TRUE(decision.accepted);
  EXPECT_FALSE(decision.substituted);
}

// A batch fetch request falls back to one row per fetch with 01S02, which
// ODBC clients handle by reading the attribute back.
TEST(StatementAttributesTest, RowArraySizeFallsBackToOne) {
  StatementAttrDecision decision =
      decideStatementAttribute(SQL_ATTR_ROW_ARRAY_SIZE, 1000);
  EXPECT_TRUE(decision.accepted);
  EXPECT_TRUE(decision.substituted);
  EXPECT_EQ(decision.sqlState, "01S02");

  SQLULEN value = 0;
  EXPECT_TRUE(fixedStatementAttribute(SQL_ATTR_ROW_ARRAY_SIZE, value));
  EXPECT_EQ(value, 1u);
}

TEST(StatementAttributesTest, QueryTimeoutFallsBackToNone) {
  StatementAttrDecision decision =
      decideStatementAttribute(SQL_ATTR_QUERY_TIMEOUT, 30);
  EXPECT_TRUE(decision.accepted);
  EXPECT_TRUE(decision.substituted);

  SQLULEN value = 99;
  EXPECT_TRUE(fixedStatementAttribute(SQL_ATTR_QUERY_TIMEOUT, value));
  EXPECT_EQ(value, 0u);
}

TEST(StatementAttributesTest, RowBindTypeIsAccepted) {
  StatementAttrDecision decision =
      decideStatementAttribute(SQL_ATTR_ROW_BIND_TYPE, 64);
  EXPECT_TRUE(decision.accepted);
  EXPECT_FALSE(decision.substituted);
}

TEST(StatementAttributesTest, BookmarksAreRefused) {
  StatementAttrDecision decision =
      decideStatementAttribute(SQL_ATTR_USE_BOOKMARKS, SQL_UB_VARIABLE);
  EXPECT_FALSE(decision.accepted);
  EXPECT_EQ(decision.sqlState, "HYC00");
  EXPECT_FALSE(decision.message.empty());

  EXPECT_TRUE(
      decideStatementAttribute(SQL_ATTR_USE_BOOKMARKS, SQL_UB_OFF).accepted);
}

TEST(StatementAttributesTest, UnknownAttributeHasAMessage) {
  StatementAttrDecision decision = decideStatementAttribute(424242, 0);
  EXPECT_FALSE(decision.accepted);
  EXPECT_EQ(decision.sqlState, "HY092");
  EXPECT_NE(decision.message.find("424242"), std::string::npos);

  SQLULEN value = 0;
  EXPECT_FALSE(fixedStatementAttribute(424242, value));
}
