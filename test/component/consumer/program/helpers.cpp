// What the library hands to a case: a scratch path, the output it captures, its own name, the seed; and the ways a case
// can end beside passing. The scenarios read what this program writes.
#include <vigine/unittest/main.h>
#include <vigine/unittest/unittest.h>

#include <iostream>
#include <string>

VIGINE_TEST(Scratch, IsTold)
{
    for (int turn = 0; turn < 2; ++turn)
        std::cout << "scratch " << vigine::unittest::uniqueTemp("store.json").generic_string() << "\n";
    std::cout << "scratch without an extension " << vigine::unittest::uniqueTemp("store").generic_string() << "\n";
}

// The captured words are never written as they are, so the scenario can tell them from words that slipped out.
VIGINE_TEST(Output, IsCaptured)
{
    vigine::unittest::captureStdout();
    vigine::unittest::captureStderr();
    std::cout << "kept from the screen" << std::flush;
    std::cerr << "kept from the error stream" << std::flush;
    const std::string error = vigine::unittest::capturedStderr();
    const std::string said  = vigine::unittest::capturedStdout();
    std::cout << "letters captured: " << said.size() << " and " << error.size() << "\n";
    std::cout << "written after the capture\n";
}

namespace
{
class Shelf : public vigine::unittest::FixtureWithParam<int>
{
};

std::string shelfName(const vigine::unittest::TestParamInfo<int> &info) { return "Shelf" + std::to_string(info.param); }
} // namespace

VIGINE_TEST_P(Shelf, Holds)
{
    std::cout << "my name is " << vigine::unittest::currentTestName() << "\n";
}

VIGINE_INSTANTIATE_TEST_SUITE_P(Listed, Shelf, vigine::unittest::ValuesIn({4, 9}), shelfName);
VIGINE_INSTANTIATE_TEST_SUITE_P(Counted, Shelf, vigine::unittest::Range(0, 3));

VIGINE_TEST(Seed, IsTold) { std::cout << "seed " << vigine::unittest::randomSeed() << "\n"; }

VIGINE_TEST(Ending, IsSkipped)
{
    VIGINE_SKIP() << "there is no lamp here";
    std::cout << "went on after the skip\n";
}

VIGINE_TEST(Ending, DISABLED_IsSwitchedOff) { VIGINE_ADD_FAILURE() << "a disabled case ran"; }

int main(int argc, char **argv)
{
    std::cout << "before the cases my name is [" << vigine::unittest::currentTestName() << "]\n";
    return vigine::unittest::run(argc, argv);
}
