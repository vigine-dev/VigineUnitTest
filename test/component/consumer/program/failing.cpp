// A case that fails on purpose: the scenario reads how a failure is reported. It is not listed to
// ctest.
#include <vigine/unittest/unittest.h>

VIGINE_TEST(Consumer, FailsOnPurpose)
{
    VIGINE_EXPECT_EQ(4, 2 + 3);
}
