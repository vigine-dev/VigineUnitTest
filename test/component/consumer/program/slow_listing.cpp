// A test program that is slow to list its cases, as any program is on a loaded machine.
#include <vigine/unittest/main.h>
#include <vigine/unittest/unittest.h>

#include <chrono>
#include <string_view>
#include <thread>

VIGINE_TEST(SlowListing, IsListedAllTheSame)
{
    VIGINE_EXPECT_TRUE(true);
}

int main(int argc, char **argv)
{
    for (int index = 1; index < argc; ++index)
    {
        if (std::string_view{argv[index]} == "--gtest_list_tests")
            std::this_thread::sleep_for(std::chrono::seconds{CONSUMER_LISTING_SECONDS});
    }
    return vigine::unittest::run(argc, argv);
}
