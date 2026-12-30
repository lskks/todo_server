#include <gtest/gtest.h>
#include <todo/version.h>

TEST(VersionTest, BasicAssertion) {
    EXPECT_EQ(todo::version(), "0.1.0");
}