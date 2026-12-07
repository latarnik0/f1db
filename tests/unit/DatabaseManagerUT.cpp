#include <gtest/gtest.h>
#include "DatabaseManager/DatabaseManager.hpp"

TEST(DatabaseManager, OpensAndCreatesSchema) {
    DatabaseManager db("/tmp/f1db_test.db");
    EXPECT_TRUE(db.isConnected());
    ASSERT_NE(db.getConnection(), nullptr);
}