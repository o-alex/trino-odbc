#pragma once

#include "../util/windowsLean.hpp"
#include <sql.h>
#include <sqlext.h>

#include <string>

#include "handles/descriptorHandle.hpp"

// One SQLColAttribute answer. Character fields set isText and text, numeric
// fields set number.
struct ColumnAttributeValue {
    bool isText = false;
    std::string text;
    SQLLEN number = 0;
};

// Answers SQLColAttribute's FieldIdentifier for one result column. Returns
// false for an identifier SQLColAttribute does not define, which the caller
// reports as HY091. columnCount excludes the bookmark column.
bool getColumnAttribute(const DescriptorField& column,
                        SQLUSMALLINT fieldIdentifier,
                        SQLSMALLINT columnCount,
                        ColumnAttributeValue& out);
