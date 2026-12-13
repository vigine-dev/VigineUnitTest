// A test program with a main of its own: what it must do first is done before the tests run.
#include <vigine/unittest/main.h>
#include <vigine/unittest/unittest.h>

namespace
{
bool prepared = false;
}

VIGINE_TEST(OwnMain, RunsAfterTheProgramPreparedItself)
{
    VIGINE_EXPECT_TRUE(prepared);
}

int main(int argc, char **argv)
{
    prepared = true;
    return vigine::unittest::run(argc, argv);
}
