#include <vigine/unittest/unittest.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <system_error>

VIGINE_TEST(Helpers, CapturedStdoutHoldsWhatWasPrinted)
{
    vigine::unittest::captureStdout();
    std::cout << "printed line" << std::endl;
    const std::string printed = vigine::unittest::capturedStdout();
    VIGINE_EXPECT_EQ(std::string("printed line\n"), printed);
}

VIGINE_TEST(Helpers, UniqueTempDiffersOnEveryCall)
{
    const auto first  = vigine::unittest::uniqueTemp("case");
    const auto second = vigine::unittest::uniqueTemp("case");
    VIGINE_EXPECT_NE(first, second);
    VIGINE_EXPECT_EQ(0U, first.filename().string().rfind("case_", 0));
}

VIGINE_TEST(Helpers, UniqueTempKeepsTheExtensionLast)
{
    const auto path = vigine::unittest::uniqueTemp("store.json");
    VIGINE_EXPECT_EQ(std::string(".json"), path.extension().string());
    VIGINE_EXPECT_EQ(0U, path.filename().string().rfind("store_", 0));
}

namespace
{
// A link where the system gives one, a junction where Windows gives a plain user none; true when
// the folder is reached.
bool linkedTo(const std::filesystem::path &target, const std::filesystem::path &link)
{
    std::error_code refused;
    std::filesystem::create_directory_symlink(target, link, refused);
#ifdef _WIN32
    if (refused)
    {
        const std::string order =
            "cmd /c mklink /J \"" + link.string() + "\" \"" + target.string() + "\" >nul";
        std::system(order.c_str()); // NOLINT(concurrency-mt-unsafe,cert-env33-c)
    }
#endif
    return std::filesystem::exists(link / "file.txt");
}
} // namespace

VIGINE_TEST(Helpers, WhatWasMadeAtAScratchPathGoesWithItsKeeper)
{
    const std::filesystem::path folder = vigine::unittest::uniqueTemp("made");
    std::filesystem::create_directories(folder / "inside");
    std::ofstream(folder / "inside" / "file.txt") << "kept no longer";
    {
        vigine::unittest::detail::ScratchPaths keeper;
        keeper.note(folder);
    }
    VIGINE_EXPECT_FALSE(std::filesystem::exists(folder));
}

VIGINE_TEST(Helpers, ALinkAtAScratchPathGoesAndWhatItPointsAtStays)
{
    const std::filesystem::path kept   = vigine::unittest::uniqueTemp("kept");
    const std::filesystem::path folder = vigine::unittest::uniqueTemp("linked");
    std::filesystem::create_directories(kept);
    std::ofstream(kept / "file.txt") << "kept";
    std::filesystem::create_directories(folder);
    VIGINE_ASSERT_TRUE(linkedTo(kept, folder / "to-kept"));
    {
        vigine::unittest::detail::ScratchPaths keeper;
        keeper.note(folder);
    }
    VIGINE_EXPECT_FALSE(std::filesystem::exists(folder));
    VIGINE_EXPECT_TRUE(std::filesystem::exists(kept / "file.txt"));
}
