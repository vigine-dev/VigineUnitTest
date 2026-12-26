// What the library hands to a case: a scratch path, the output it captures, its own name, the seed; and the ways a case
// can end beside passing. The scenarios read what this program writes.
#include <vigine/unittest/main.h>
#include <vigine/unittest/unittest.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <system_error>

VIGINE_TEST(Scratch, IsTold)
{
    for (int turn = 0; turn < 2; ++turn)
        std::cout << "scratch " << vigine::unittest::uniqueTemp("store.json").generic_string() << "\n";
    std::cout << "scratch without an extension " << vigine::unittest::uniqueTemp("store").generic_string() << "\n";
}

// A file, a folder with a file that may not be written, and a folder with a
// link to the folder the scenario keeps.
VIGINE_TEST(Scratch, IsFilled)
{
    const std::filesystem::path file   = vigine::unittest::uniqueTemp("store.json");
    const std::filesystem::path folder = vigine::unittest::uniqueTemp("shelf");
    const std::filesystem::path linked = vigine::unittest::uniqueTemp("linked");
    std::ofstream(file) << "{}";
    std::filesystem::create_directories(folder / "inside");
    std::ofstream(folder / "inside" / "locked.txt") << "locked";
    std::filesystem::permissions(folder / "inside" / "locked.txt",
                                 std::filesystem::perms::owner_read);
    std::filesystem::create_directories(linked);
    const char *kept = std::getenv("CONSUMER_KEPT"); // NOLINT(concurrency-mt-unsafe)
    std::error_code refused;
    if (kept != nullptr)
    {
        // Where the system lets neither a link nor a junction be made the folder
        // stays plain.
        std::filesystem::create_directory_symlink(kept, linked / "to-kept", refused);
#ifdef _WIN32
        if (refused)
        {
            // Windows gives a plain user no link, and a junction needs no right: the folder kept is reached by one.
            const std::string order =
                "cmd /c mklink /J \"" + (linked / "to-kept").string() + "\" \"" + kept + "\" >nul";
            std::system(order.c_str()); // NOLINT(concurrency-mt-unsafe,cert-env33-c)
        }
#endif
    }
    const int filled = static_cast<int>(std::filesystem::exists(file)) +
                       static_cast<int>(std::filesystem::exists(folder)) +
                       static_cast<int>(std::filesystem::exists(linked));
    std::cout << "filled " << filled << "\n";
    if (std::filesystem::exists(linked / "to-kept" / "file.txt"))
    {
        std::cout << "the kept folder is reached\n";
    }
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
